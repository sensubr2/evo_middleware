/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	Catalog properties module
							Implementation of properties functions.

  ===========================================================================
  VSS file:    $Workfile: properties.c $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 16/09/07 12:14 $    $Modtime: 16/09/07 12:14 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "catalog_common.h"
#include "xca.h"
#include "pscca.h"
#include "xsched.h"
#include "xsems.h"
#include "xsetup.h"
#include "xmalloc.h"
#include "expiry.h"
#include "pvr.h"
#include "record.h"
#include "rb.h"
#include "ppvman.h"
#include "event.h"
#include "type2str.h"
#include "mil_xtv_xcatalog_milestones.h"
#include "mil_debug_api.h"
#include "xutils.h"
#include "plugin_pdl.h"
#include "pvr_type2str.h"
#include "xdevman_xtv.h"
#include "x37_xdevman.h"
#include "catalog_common.h"
#include "ctlg_transcode.h"
#include "proputils.h"
#include "transcode.h"

#ifdef XTVSER_FEATURE_EMD_SUPPORT
#include "dp_xtvutil.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)

/* help to convert between bitmask prop to the boolean prop */
#define XCATALLOG_BIT_2_BOOL_PROP(bit,xcat_prop)  case bit: {*xcat_bool_prop_out = xcat_prop;} break;

#define GRACE_FROM_RENTAL (0.2)
static XCATALOG_FUNC_TABLE catalog_table[XDB_LASTDB];

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

#define MACRO_ROUTER_GET(TYPE,val)\
{\
			XUSHORT db_id;\
			db_id = prog_handle>>12;\
			if((db_id)&&(prog_handle!=XPROGHANDLE_ILLEGAL))\
			{\
				if(CATALOG_IsTranscodeProp(prop_num))\
				{\
					stat = catalog_table[db_id].GetProp##TYPE##_func(cat_handle,prog_handle,prop_num,val);\
					return stat;\
				}\
				else\
				{\
					/*i have to read from jopa database*/\
					/*check if there is permission to read the property from catalog*/\
					if (XTRUE == CATALOG_IsForeignProperty(prop_num))\
					{\
						XPROGHANDLE		src_handle = XPROGHANDLE_ILLEGAL;\
						stat = TRANSCODE_GetPropShort(cat_handle,prog_handle,E_XCATALOG_PROP_SOURCE_PROG_HANDLE,&src_handle);\
                        prog_handle = src_handle;\
                   	}\
					else\
					{\
						/*property is not common, so read is not allowed.Hence returning default values*/\
						return(CATALOG_GetDefault##TYPE##Value(prop_num,(void*)val));\
					}\
				}\
			}\
}



#define MACRO_ROUTER_SET(TYPE,val,do_commit)\
		{\
			XUSHORT db_id;\
            db_id = prog_handle>>12;\
			if((db_id)&&(prog_handle!=XPROGHANDLE_ILLEGAL))\
			{\
				if(CATALOG_IsTranscodeProp(prop_num)){\
					stat = catalog_table[db_id].SetProp##TYPE##_func(cat_handle,prog_handle,prop_num,val);\
					/*commit the catalog*/\
					return stat;\
				}\
				else\
				{\
					/*CANT set catalog properties using transcode handle*/\
					return E_CATALOG_CANT_SET_PROP;\
				}\
			}\
          }

#endif
/* 22032013: Change done for MRDVR CD:Bill On View Start */
#define CA_SIZE_ALIGNMENT	(16)
/* 22032013: Change done for MRDVR CD:Bill On View end */


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


PRVFUNC XSTATUS CATALOG_setRequiredUpdates(XCATALOG_PROP prop_num,
										   XULONG val,
										   XUCHAR *updates);

PRVFUNC XSTATUS CATALOG_handlePropertyUpdate(XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XCATALOG_PROP prop_num,
											 XULONG val,
											 XULONG old_val,
											 XBOOL is_temp);
#ifdef RECORD_EXTENSIONS
PRVFUNC XSTATUS CATALOG_CallUpdates(XCATHANDLE cat_handle,
									XPROGHANDLE prog_handle);
PRVFUNC XSTATUS CATALOG_UpdateStartTimeInternal(XCATHANDLE cat_handle,
												XPROGHANDLE prog_handle,
												XBOOL is_temp);

PRVFUNC XSTATUS CATALOG_UpdateDurationInternal(XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle,
											   XBOOL is_temp);

PRVFUNC XSTATUS CATALOG_SynchronizeTimesInternal(XCATHANDLE cat_handle);
#endif

PRVFUNC XSTATUS CATALOG_notifyBitsOfPropertyChanged(XCATHANDLE cat_handle,
													XPROGHANDLE prog_handle,
													XCATALOG_PROP prop_num,
													XULONG val,
													XULONG old_val);

PRVFUNC XSTATUS CATALOG_GetPropBoolFromBitMaskProp ( _in_  XCATALOG_PROP xcat_bimask_prop_num,
													_in_  XUCHAR bit,
													_out_ XCATALOG_PROP *xcat_bool_prop_out);

PRVFUNC XSTATUS CATALOG_setEventToRecord(XCATHANDLE cat_handle,
										 XPROGHANDLE prog_handle,
										 XBOOL is_set);

PRVFUNC XSTATUS CATALOG_setEventToResumeRecord(XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle,
											   XBOOL is_set);

PRVFUNC XSTATUS CATALOG_OnStrategyRecordSet(XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle);

PRVFUNC XSTATUS CATALOG_OnStrategyRemindSet(XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle);

PRVFUNC XSTATUS CATALOG_OnStrategyResumeSet(XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle);

PRVFUNC XSTATUS CATALOG_UpdatePvrProperties (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle);
#if 0

PRVFUNC XSTATUS CATALOG_CopyRemindPropsToRec (XCATHANDLE cat_handle _in_,
											  XPROGHANDLE prog_handle_remind _in_,
											  XPROGHANDLE prog_handle_rb _in_);
#endif

PRVFUNC XSTATUS CATALOG_IsPlatformHDcapable (XBOOL *isHDcapable);

PRVFUNC XSTATUS CATALOG_GetDSATProgramSize (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XULONG *size);

PRVFUNC XSTATUS CATALOG_CheckPriorityBoundaries(_in_ XCATHANDLE	cat_handle, _in_ XULONG val);
PRVFUNC XSTATUS CATALOG_SetDiskQuotaId(_in_ XCATHANDLE	cat_handle,
									   _in_ XPROGHANDLE prog_handle,
									   _in_ XULONG		val);

PRVFUNC XSTATUS CATALOG_SetNewScheduledEventStatus(_in_ XCATHANDLE	cat_handle,
												   _in_ XPROGHANDLE prog_handle,
												   _in_ XULONG		old_booking_stat);

#ifdef XTVSER_CONFIG_EXTENDED_EVENT_INFO_4KBYTES
PRVFUNC XSTATUS CATALOG_Get4KBExtendedEventInfo(XCATHANDLE cat_handle,
									  XPROGHANDLE prog_handle,XDATA* data);
#endif

PRVFUNC XSTATUS CATALOG_Set4KBExtendedEventInfo(XCATHANDLE cat_handle,
   	                                  XPROGHANDLE prog_handle,
   	                                  XDATA* data);

PRVFUNC XBOOL CATALOG_isPrevDelAndCurrentSFRB(_in_ XCATHANDLE	cat_handle,
												   _in_ XPROGHANDLE prog_handle);

#ifdef XTVSER_FEATURE_EMD_SUPPORT
/*send property update to ppvr db*/
PRVFUNC XSTATUS CATALOG_PropertyUpdatePPVRDB(XCATHANDLE cat_handle, XPROGHANDLE prog_handle, XCATALOG_PROP prop_num ,void* data);
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/

PUBFUNC XSTATUS XCATALOG_SetProjectFunctions  (_in_ XCATALOG_FUNC_TABLE* ctlg_table ,_in_ XUSHORT db_id)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SetProjectFunctions)
	XSTATUS stat=X_OK;

	catalog_table[db_id].GetPropNumber_func = ctlg_table->GetPropNumber_func;
	catalog_table[db_id].GetPropXI64_func	= ctlg_table->GetPropXI64_func;
	catalog_table[db_id].GetPropBool_func	= ctlg_table->GetPropBool_func;
	catalog_table[db_id].GetPropLong_func	= ctlg_table->GetPropLong_func;
	catalog_table[db_id].GetPropShort_func	= ctlg_table->GetPropShort_func;
	catalog_table[db_id].GetPropChar_func	= ctlg_table->GetPropChar_func;
	catalog_table[db_id].GetPropData_func	= ctlg_table->GetPropData_func;
	catalog_table[db_id].GetPropString_func	= ctlg_table->GetPropString_func;
	catalog_table[db_id].SetPropNumber_func	= ctlg_table->SetPropNumber_func;
	catalog_table[db_id].SetPropData_func	= ctlg_table->SetPropData_func;
	catalog_table[db_id].SetPropString_func	= ctlg_table->SetPropString_func;
	catalog_table[db_id].SetPropXI64_func	= ctlg_table->SetPropXI64_func;
	catalog_table[db_id].SetPropLong_func	= ctlg_table->SetPropLong_func;
	catalog_table[db_id].SetPropShort_func	= ctlg_table->SetPropShort_func;
	catalog_table[db_id].SetPropChar_func	= ctlg_table->SetPropChar_func;
	catalog_table[db_id].SetPropBool_func	= ctlg_table->SetPropBool_func;
	catalog_table[db_id].GetPropertyInfo_func = ctlg_table->GetPropertyInfo_func;
	catalog_table[db_id].IsPropInitialized_func = ctlg_table->IsPropInitialized_func;
	return stat;
}

PUBFUNC XSTATUS XCATALOG_GetPropertyInfo (_in_ XCATHANDLE cat_handle,
                                          _in_ XCATALOG_PROP prop_num,
                                          _out_ XUSHORT *prop_size,
                                          _out_ XPROP_TYPE *prop_type)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_GetPropertyInfo)

    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/


	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

	if((stat == X_OK)&&(prop_num >= XCATALOG_PROP_TRANSCODE_RANGE_START)&&(prop_num <= XCATALOG_PROP_TRANSCODE_RANGE_END))
	{
		stat = catalog_table[XDB_TRANSCODE].GetPropertyInfo_func(cat_handle,prop_num,prop_size,prop_type);
		return stat;
	}
#endif
    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    if (stat == X_OK) {
		switch (prop_num) {
			case E_XCATALOG_PROP_FG_DEST_XLOCATOR:
				/* this prop is not held in the DB so we return its type without calling XINFO */
				*prop_type = E_XPROP_TYPE_CHAR;
				*prop_size = sizeof (XLOCATOR);
				break;

			case E_XCATALOG_PROP_STRATEGY_FOREGROUND:
                /* this prop is not held in the DB so we return its type without calling XINFO */
                *prop_type = E_XPROP_TYPE_BOOLEAN;
                *prop_size = 1;
                break;

#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined(XTVSER_CONFIG_PROJECT_MOR)	/*In Sky+ STB's we want to reduce the memory allocated to the DB*/

            case E_XCATALOG_PROP_MULTI_PART:
                *prop_type = E_XPROP_TYPE_BOOLEAN;
                *prop_size = 1;
                break;

            case E_XCATALOG_PROP_DISK_QUOTA_ID:
            case E_XCATALOG_PROP_FED:
            case E_XCATALOG_PROP_PED:
            case E_XCATALOG_PROP_MED:
                *prop_type = E_XPROP_TYPE_ULONG;
                *prop_size = 1;
                break;

            case E_XCATALOG_PROP_PECM_STATE:
                *prop_type = E_XPROP_TYPE_UCHAR;
                *prop_size = 1;
                break;

#endif
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL_GP
			case E_XCATALOG_PROP_RENTAL_GRACE_PERIOD:
				*prop_type = E_XPROP_TYPE_ULONG;
				*prop_size = 1;
				break;
#endif
        default:
            /*get prop information*/
            stat = XINFO_GetPropInfo(cat_handle,prop_num,prop_size,prop_type);
        }
    }

    /*unlock catalog*/

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetPropData(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP     prop_num,
            _in_ XCDATA         *pData)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SetPropData)

	XSTATUS stat;
	XCATHANDLE temp_cat_handle;

	stat = X_OK;
	temp_cat_handle = XCATHANDLE_ILLEGAL;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

	MACRO_ROUTER_SET(Data,pData,XTRUE)

#endif

	temp_cat_handle = cat_handle;

	if (stat == X_OK) {
        stat = CATALOG_SetPropDataInternal (temp_cat_handle, prog_handle, prop_num, pData, XTRUE);
	}

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_SetPropDataInternal(XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XCATALOG_PROP prop_num,
											 XCDATA *data,
											 XBOOL do_commit _in_)
{
    XDEBUG_DEFINE_FUNC(CATALOG_SetPropDataInternal)

    XSTATUS stat = X_OK; /*function status*/
	XBOOL isLegal = XFALSE; /* is data to set is legal */
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/

    XBOOL is_temp = XFALSE;           /*is program temporary*/
    XUCHAR updates = UPDATE_DEFAULT;  /*updates need to be done to catalog*/
    XUSHORT prop_max_len = 0;
    XDB_PROP_FLAGS prop_flags = (XDB_PROP_FLAGS)0;
    XCA_HANDLE_TYPE xca_handle;

	/* 22032013: Change done for MRDVR CD:Bill On View Start */
	XCHAR	*input_buffer=XNULL;
	XCHAR	*output_buffer=XNULL;
	XULONG	size_aligned;
	XULONG	enc_size;
	XCDATA	temp_data={XNULL, 0};
	XUCHAR   unusedkey = 0;
	VERIFIER_OPERATION_CRYPTO_KEY_DATA	crypto_data;
	/* 22032013: Change done for MRDVR CD:Bill On View End */
    XPURCHASED_OFFER_TYPE purchOffType = E_XPURCHASED_OFFER_TYPE_UNDEF;


XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
/* flag indicating whether extended event info size is 4K bytes or not */
#ifdef XTVSER_CONFIG_EXTENDED_EVENT_INFO_4KBYTES
	XBOOL ext_evt_info_4kb = XTRUE;
#else
	XBOOL ext_evt_info_4kb = XFALSE;
#endif

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

    MACRO_ROUTER_SET(Data,data,do_commit)
#endif

	/* Can not set properties that are not implemented */
	if( (stat == X_OK) && (CATALOG_IsNotImplemented(prop_num) == XTRUE) ){
		stat = XCATALOG_ERR_CANT_SET_PROP;
		CATALOG_DEBUG_PRINT_CATALOG_INFO(cat_handle,XTRUE);
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
		"Can't set property that is not implemented, number = %d",prop_num);
		XDEBUG_ASSERT_ZERO("can't set property that is not implemented");
	}

	/* Virtual properties can not be set */
	if( (stat == X_OK) && (CATALOG_IsVirtual(prop_num) == XTRUE) ){
		stat = XCATALOG_ERR_CANT_SET_PROP;
		CATALOG_DEBUG_PRINT_CATALOG_INFO(cat_handle,XTRUE);
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
		"Can't set property a virtual property, number = %d",prop_num);
		XDEBUG_ASSERT_ZERO("can't set a virtual property");
	}

	/* If required, check validation of value */
	if( (stat == X_OK) && (CATALOG_IsValidationRequeired(prop_num) == XTRUE) ){
		stat = CATALOG_IsLegalPropData(cat_handle,prog_handle,prop_num,data,&isLegal);
		if((stat == X_OK) && (isLegal == XFALSE)){
			stat = XCATALOG_ERR_INVALID_PARAMS;
		}
	}


    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    switch (prop_num) {
    case E_XCATALOG_PROP_CA_SERV_DATA:
        /*josie added for 2377271 - added for Buy to Own Feature*/
        stat = XCATALOG_GetPropChar (cat_handle, prog_handle,
                E_XCATALOG_PROP_PURCHASED_OFFER_TYPE, (XUCHAR*)&purchOffType);
        if(XSTATUS_OK == stat) {
            if (E_XPURCHASED_OFFER_TYPE_BUYTOOWN == purchOffType
                || E_XPURCHASED_OFFER_TYPE_ISU == purchOffType)
                /*if this event is Buy to Own or ISU, need not add in PPV db.*/
                break;
        }

        /* Add event to ppv manager db */
        if ((stat == X_OK) && (data->length > 0)) {
            xca_handle.ca_info_length = data->length;
            memcpy (xca_handle.ca_info, data->data, data->length);
            stat = PSCCA_AddItem (cat_handle, prog_handle,
				xca_handle);
        }
        else if (stat == X_OK) {
            /* If length = 0 , that means event has no ca handle
			and need to remove previous handle if such existed. */
            stat = PSCCA_DeleteItem (cat_handle,
				prog_handle, XFALSE);
        }
#ifdef SUPPORT_OLD_XCA
        /* Set ca data length in db - for rollback support. */
        if (stat == X_OK) {
            stat = XINFO_Write_Prop_Num (cat_handle, prog_handle,

				E_XCATALOG_PROP_CA_SERV_DATA_LENGTH, data->length);
		/* add the update to the ppvr db here*/


#ifdef XTVSER_FEATURE_EMD_SUPPORT
		if (stat == X_OK)
			CATALOG_PropertyUpdatePPVRDB(cat_handle,prog_handle,E_XCATALOG_PROP_CA_SERV_DATA_LENGTH, &(data->length));
#endif
        }
#endif
        /* TODO: in future release - store ca handle
			only in ppv manager db and not in event db */
        break;

/* if a separate property is available for the length of extended event info, then store the length */
#ifdef E_XCATALOG_PROP_EXTENDED_EVENT_INFO_LENGTH
	case E_XCATALOG_PROP_EXTENDED_EVENT_INFO:
		/* Set Extended Event data length in db */
		if (stat == X_OK)
		{
			stat = XINFO_Write_Prop_Num (cat_handle, prog_handle,
						E_XCATALOG_PROP_EXTENDED_EVENT_INFO_LENGTH, data->length);
			/* add the update to the ppvr db here*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
			if (stat == X_OK)
				CATALOG_PropertyUpdatePPVRDB(cat_handle,prog_handle,
						E_XCATALOG_PROP_EXTENDED_EVENT_INFO_LENGTH, &(data->length));
#endif
		}

		break;

#endif

	case E_XCATALOG_PROP_CONTENT_ID:
		if(stat == X_OK) {
			stat = XINFO_Write_Prop_Num (cat_handle, prog_handle,
						E_XCATALOG_PROP_CONTENT_ID_LENGTH, data->length);

		/* add the update to the ppvr db here*/
#ifdef XTVSER_FEATURE_EMD_SUPPORT
		if (stat == X_OK)
			CATALOG_PropertyUpdatePPVRDB(cat_handle,prog_handle,
					E_XCATALOG_PROP_CONTENT_ID_LENGTH, &(data->length));
#endif
		}
		break;
	case E_XCATALOG_PROP_CONTENT_INSTANCE_ID:
		if(stat == X_OK) {
			stat = XINFO_Write_Prop_Num (cat_handle, prog_handle,
						E_XCATALOG_PROP_CONTENT_INSTANCE_ID_LENGTH, data->length);
		}
		break;

    case E_XCATALOG_PROP_PARENT_GROUP_ID:
        if(stat == X_OK) {
            stat = XINFO_Write_Prop_Num (cat_handle, prog_handle,
                        E_XCATALOG_PROP_PARENT_GROUP_ID_LENGTH, data->length);
        }
        break;

	case E_XCATALOG_PROP_GROUP_ID:
		if(stat == X_OK) {
			stat = XINFO_Write_Prop_Num (cat_handle, prog_handle,
						E_XCATALOG_PROP_GROUP_ID_LENGTH, data->length);

		/*add the update to the ppvr db here*/
#ifdef XTVSER_FEATURE_EMD_SUPPORT
		if (stat == X_OK)
			CATALOG_PropertyUpdatePPVRDB(cat_handle,prog_handle,
					E_XCATALOG_PROP_GROUP_ID_LENGTH, &(data->length));
#endif
		}
		break;

	case E_XCATALOG_PROP_LICENSE_BLOB:
		if(stat == X_OK) {
			stat = XINFO_Write_Prop_Num (cat_handle, prog_handle,
						E_XCATALOG_PROP_LICENSE_BLOB_LENGTH, data->length);

		/* add the update to the ppvr db here*/
#ifdef XTVSER_FEATURE_EMD_SUPPORT
		if (stat == X_OK)
			CATALOG_PropertyUpdatePPVRDB(cat_handle,prog_handle,
					E_XCATALOG_PROP_LICENSE_BLOB_LENGTH, &(data->length));
#endif
		}
		break;

	case E_XCATALOG_PROP_SUB_LICENSE_BLOB:
		if(stat == X_OK) {
			stat = XINFO_Write_Prop_Num (cat_handle, prog_handle,
						E_XCATALOG_PROP_SUB_LICENSE_BLOB_LENGTH, data->length);

		/* add the update to the ppvr db here*/
#ifdef XTVSER_FEATURE_EMD_SUPPORT
		if (stat == X_OK)
			CATALOG_PropertyUpdatePPVRDB(cat_handle,prog_handle,
					E_XCATALOG_PROP_SUB_LICENSE_BLOB_LENGTH, &(data->length));
#endif
		}
		break;

    default:
        break;
    }

    /* Check parameters */
#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined(XTVSER_CONFIG_PROJECT_MOR) 	/*In Sky+ STB's we want to reduce the memory allocated to the DB*/
	if ( prop_num != E_XCATALOG_PROP_REASON_TEXT )
	{
#endif
    if (stat == X_OK) {
        stat = XINFO_Get_Prop_Len(cat_handle, prop_num, &prop_max_len,
			&prop_flags);
    }

/* read the max property length and make sure that the set is within the max length.
  * However, one property is an exception:
  * if the extended event info property is of 4 kbytes, then application thinks that the length is
  * 4kBytes, but internal to xcatalog it is 1kByte + 3 kBytes so we need to check differently here.
  * After the length check, writo to the XINFO DB.
  */
	/* first check for extended event info property */
	if ((stat == X_OK) && (ext_evt_info_4kb == XTRUE) && (prop_num == E_XCATALOG_PROP_EXTENDED_EVENT_INFO))
	{
		if(data->length > XCATALOG_EXTENDED_EVENT_INFO_MAX_LEN)
		{
        	stat = XSTATUS_PARAM_ERROR;
		}
		else
		{
			stat = CATALOG_Set4KBExtendedEventInfo(cat_handle, prog_handle, (XDATA *) data);
		}
	}
	/* extended evt info = 1kBytes and all other properties */
	else if (stat == X_OK)
	{

		if(data->length > prop_max_len)
		{
			XDEBUG_ERROR_3(0u,"Length mismatch prop_id[%d] len[%d] > prop_max_len[%d]",prop_num,data->length,prop_max_len);
			stat = XSTATUS_PARAM_ERROR;
		}
		else
		{
			/*
			  Explictly compared against the property value instead of using generic API CATALOG_IsEncrypted
			  because at present only one property of this kind is used. There no need to be generic as being specific is more
			  safer than being genric
			*/
			/* 22032013: Change done for MRDVR CD:Bill On View Start */
			if((prop_num==E_XCATALOG_PROP_VIEWED_STATUS)&&(stat==X_OK))
			{
				XDEBUG_LOW_REPORT_1 (0u, "prop:%d is encrypted", prop_num);

				if(((data->length)% CA_SIZE_ALIGNMENT)==0)
                                                      size_aligned = data->length;
                                              else
                                                       size_aligned = (data->length+(CA_SIZE_ALIGNMENT-(data->length%CA_SIZE_ALIGNMENT)));

				XDEBUG_LOW_REPORT_3 (0u, "prop_max_len : %d size_aligned:%d input length:%d", prop_max_len, size_aligned, data->length );

				input_buffer = (XCHAR* )xcalloc(size_aligned, 1);
				if(input_buffer==XNULL)
				{
					stat = XSTATUS_ERROR;
				}

                if(stat==X_OK)
                {
				    memcpy ((void *)input_buffer, (void *)data->data, data->length );
                }


				output_buffer = (XCHAR* )xcalloc(size_aligned, 1);

				if(output_buffer==XNULL)
				{
					stat = XSTATUS_ERROR;
				}

				if(stat==X_OK)
				{

					crypto_data.key_type = VERIFIER_OPERATION_CRYPTO_KEY_TYPE_INDEX;
					/*
						Conflicts with initial design where program ID is passed as the key
						Following code was done as per the suggestion from casm team
					*/
                    crypto_data.key_length = sizeof(XUCHAR);
                    crypto_data.key_data = (XUCHAR *)&unusedkey;
					enc_size = size_aligned;

					stat = XMW_PerformVerifierOperation(
										VERIFIER_OPERATION_TYPE_ENCRYPT,
										&crypto_data,
										input_buffer,
										size_aligned,
										output_buffer,
										&enc_size );


					XDEBUG_LOW_REPORT_5 (0u, "input_buffer:%x output_buffer:%x size_aligned:%d enc_size:%d stat:%d",
									input_buffer,
									output_buffer,
									size_aligned,
									enc_size,
									stat);
				}

				XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

				temp_data.data = output_buffer;
				temp_data.length = enc_size;

				stat = XINFO_Write_Prop_Data(cat_handle, prog_handle, prop_num, (XDATA *) &temp_data);
				/* add the update to the ppvr db here*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
				if (stat == X_OK)
					CATALOG_PropertyUpdatePPVRDB(cat_handle,prog_handle,prop_num, &temp_data);
#endif



				if(input_buffer!=XNULL)
				{
					xcfree (input_buffer);
				}

				if(output_buffer!=XNULL)
				{
					xcfree (output_buffer);
				}
				XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

			}
			else
			{
			stat = XINFO_Write_Prop_Data(cat_handle, prog_handle, prop_num, (XDATA *) data);
			/* add the update to the ppvr db here*/
#ifdef XTVSER_FEATURE_EMD_SUPPORT
				if (stat == X_OK)
					CATALOG_PropertyUpdatePPVRDB(cat_handle,prog_handle,prop_num, data);
#endif
		}
			/* 22032013: Change done for MRDVR CD:Bill On View end */
		}
    }

#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined(XTVSER_CONFIG_PROJECT_MOR)	/*In Sky+ STB's we want to reduce the memory allocated to the DB*/
	}
#endif
    if (stat == X_OK) {
        stat = XCATALOG_GetPropU8 (cat_handle,
			prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, &updates);
    }
    if (stat == X_OK) {
        is_temp = (XBOOL)UPDATE_IS_TEMP (updates);
    }

    /* SARA: We do the commit here because it might affect
		the current filter and remove the program from it. */
    /*if not temp item, needs to commit any action*/
    if ((stat == X_OK) && (is_temp == XFALSE) && (do_commit == XTRUE)) {
        if (CATALOG_IsCommitSort(prop_num)) {
            stat = CATALOG_CommitItem (cat_handle,
				prog_handle, E_COMMIT_CHANGE_SORT);
        }
        /*since we don't support this diffrence between filter and sort
			at the moment, in both cases it will be change sort*/
        else if (CATALOG_IsCommitFilter(prop_num)) {
            stat = CATALOG_CommitItem (cat_handle,
				prog_handle, E_COMMIT_CHANGE_SORT);
        }
    }

    /* notify clients property has changed */
    if (stat == X_OK) {
        stat = CATALOG_notifyPropertyChanged(cat_handle, prog_handle, prop_num,XTRUE);
    }

    /* Save action for journaling */
    if (stat == X_OK) {
		stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);
    }

	if(stat == X_OK) {
		CATALOG_DEBUG_SaveAction(prog_id, cat_handle, E_XCATALOG_JOURNAL_ACTION_MODIFY, prop_num);
	}

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);
}


/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetPropString(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP     prop_num,
            _in_ XUCHAR         *str)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SetPropString)

	XSTATUS stat;
	XCATHANDLE temp_cat_handle;

	stat = X_OK;
	temp_cat_handle = XCATHANDLE_ILLEGAL;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	MACRO_ROUTER_SET(String,str,XTRUE)
#endif

	temp_cat_handle = cat_handle;

	if (stat == X_OK) {
        stat = CATALOG_SetPropStringInternal (temp_cat_handle, prog_handle, prop_num, str, XTRUE);
	}

    return CATALOG_DEBUG_RETURN (stat);
}


/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetPropStringInternal(XCATHANDLE cat_handle _in_,
											  XPROGHANDLE prog_handle _in_,
											  XCATALOG_PROP prop_num _in_,
											  XUCHAR *str _in_,
											  XBOOL do_commit _in_)
{
    XDEBUG_DEFINE_FUNC(CATALOG_SetPropStringInternal)

    XSTATUS stat = X_OK; /*function status*/
	XBOOL isLegal = XFALSE; /* is str to set is legal */
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
    XBOOL is_temp = XFALSE;           /*is program temporary*/
    XUCHAR updates = UPDATE_DEFAULT;  /*updates need to be done to catalog*/
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    MACRO_ROUTER_SET(String,str,do_commit)
#endif

	/* Can not set properties that are not implemented */
	if( (stat == X_OK) && (CATALOG_IsNotImplemented(prop_num) == XTRUE) ){
		stat = XCATALOG_ERR_CANT_SET_PROP;
		CATALOG_DEBUG_PRINT_CATALOG_INFO(cat_handle,XTRUE);
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
		"Can't set property that is not implemented, number = %d",prop_num);
		XDEBUG_ASSERT_ZERO("can't set property that is not implemented");
	}

	/* Virtual properties can not be set */
	if( (stat == X_OK) && (CATALOG_IsVirtual(prop_num) == XTRUE) ){
		stat = XCATALOG_ERR_CANT_SET_PROP;
		CATALOG_DEBUG_PRINT_CATALOG_INFO(cat_handle,XTRUE);
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
		"Can't set property a virtual property, number = %d",prop_num);
		XDEBUG_ASSERT_ZERO("can't set a virtual property");
	}

	/* If required, check validation of value */
	if( (stat == X_OK) && (CATALOG_IsValidationRequeired(prop_num) == XTRUE) ){
		stat = CATALOG_IsLegalPropString(cat_handle,prog_handle,prop_num,str,&isLegal);
		if((stat == X_OK) && (isLegal == XFALSE)){
			stat = XCATALOG_ERR_INVALID_PARAMS;
		}
	}

    /*lock catalog*/


    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK) {
        stat = XINFO_Write_Prop_Str(cat_handle, prog_handle,
			prop_num, str);
	/*add the update to the ppvr db here*/
#ifdef XTVSER_FEATURE_EMD_SUPPORT
		if (stat == X_OK)
			CATALOG_PropertyUpdatePPVRDB( cat_handle,prog_handle,prop_num, str);
#endif
    }
    if (stat == X_OK) {
        stat = XCATALOG_GetPropU8 (cat_handle,
			prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, &updates);
    }
    if (stat == X_OK) {
        is_temp = (XBOOL)UPDATE_IS_TEMP (updates);
    }

    /* SARA: We do the commit here because it might affect
		the current filter and remove the program from it. */
    /*if not temp item, needs to commit any action*/
    if ((stat == X_OK) && (is_temp == XFALSE) && (do_commit == XTRUE)) {
        if (CATALOG_IsCommitSort(prop_num)) {
            stat = CATALOG_CommitItem (cat_handle,
				prog_handle, E_COMMIT_CHANGE_SORT);
        }
        /*since we don't support this difference between filter and sort
			at the moment, in both cases it will be change sort*/
        else if (CATALOG_IsCommitFilter(prop_num)) {
            stat = CATALOG_CommitItem (cat_handle,
				prog_handle, E_COMMIT_CHANGE_SORT);
        }
    }

    /* notify clients property has changed */
    if (stat == X_OK) {
        stat = CATALOG_notifyPropertyChanged(cat_handle, prog_handle, prop_num,XTRUE);
    }

    /* Save action for journaling */
    if (stat == X_OK) {
		stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);
    }

	if(stat == X_OK) {
		CATALOG_DEBUG_SaveAction(prog_id, cat_handle, E_XCATALOG_JOURNAL_ACTION_MODIFY, prop_num);
	}

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);
}


/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetPropNumber(
        _in_ XCATHANDLE     cat_handle,
        _in_ XPROGHANDLE prog_handle,
        _in_ XCATALOG_PROP     prop_num,
        _in_ XULONG         val)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SetPropNumber)

	XSTATUS stat;
	XBOOL is_psc;
	XCATHANDLE temp_cat_handle;

	stat = X_OK;
	temp_cat_handle = XCATHANDLE_ILLEGAL;
	is_psc = XFALSE;

#ifdef XTVSER_FEATURE_EMD_SUPPORT
    XULONG old_val = 0;
    XSTATUS cat_lock_stat = 0;

#endif

	stat = PSC_GetFatalError();

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	MACRO_ROUTER_SET(Number,val,XTRUE)
#endif

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}
    if ((stat==X_OK) && (CATALOG_IsWriteProtect(prop_num))) {
        stat=CATALOG_IsPscCatalog(cat_handle, &is_psc);
        if ((stat==X_OK) && (!is_psc)) {
			stat=E_CATALOG_CANT_SET_PROP;
        }
    }



	temp_cat_handle = cat_handle;

#ifdef XTVSER_FEATURE_EMD_SUPPORT
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }
    /* Set the property value only if the values are different */
    stat =  XCATALOG_GetPropNumber(cat_handle,prog_handle,prop_num,&old_val);
    if (stat == X_OK && old_val == val)
    {
        /* unlock catalog */
        if (cat_lock_stat == X_OK)
            cat_lock_stat = XCATALOG_Unlock (cat_handle);

        if ((cat_lock_stat != X_OK) && (stat == X_OK))
            stat = cat_lock_stat;
        return stat;
    }

#endif
	if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (temp_cat_handle, prog_handle, prop_num, val, XTRUE);
	}

	if (stat != X_OK)
		XDEBUG_HIGH_REPORT_2(0u,"error setting prop no %d to val %d", prop_num, val);

#ifdef XTVSER_FEATURE_EMD_SUPPORT
    /* unlock catalog */
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);

    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

#endif
    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetPropNumberInternal(XCATHANDLE cat_handle _in_,
											  XPROGHANDLE prog_handle _in_,
											  XCATALOG_PROP prop_num _in_,
											  XULONG val _in_,
											  XBOOL do_commit _in_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetPropNumberInternal)

    XSTATUS		stat;
    XSTATUS		temp_stat = XSTATUS_OK;
	XBOOL		is_lock = XFALSE;
	XBOOL		is_legal;						/* is val to set is legal */
    XBOOL		is_temp;						/* is program temporary */
    XUCHAR		updates = UPDATE_DEFAULT;		/* updates need to be done to catalog */
    XULONG		old_val = 0;
	XUSHORT		prop_size = 0;
	XPROP_TYPE	prop_type;
	XBOOL		is_changed = XFALSE;
	XULONG		old_booking_stat;
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    MACRO_ROUTER_SET(Number,val,do_commit)
#endif

	if (CATALOG_IsNotImplemented(prop_num) == XTRUE)
	{	/* Can not set properties that are not implemented */
		stat = XCATALOG_ERR_CANT_SET_PROP;
		CATALOG_DEBUG_PRINT_CATALOG_INFO(cat_handle,XTRUE);
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
		"Can't set property that is not implemented, number = %d", prop_num);
		XERR_AB(stat == XSTATUS_OK);
	}

	/* Virtual properties can not be set */
#ifndef SET_NEW_STATUS_PROPERTIES
	if( (CATALOG_IsVirtual(prop_num) == XTRUE) &&
		(CATALOG_IsPdlTreat(cat_handle,prog_handle,prop_num) == XFALSE) ){
#else /* SET_NEW_STATUS_PROPERTIES */
	if( (CATALOG_IsVirtual(prop_num) == XTRUE) ){
#endif /* SET_NEW_STATUS_PROPERTIES */

		stat = XCATALOG_ERR_CANT_SET_PROP;
		CATALOG_DEBUG_PRINT_CATALOG_INFO(cat_handle,XTRUE);
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
				"Can't set property a virtual property, number = %d", prop_num);
		XERR_AB(stat == XSTATUS_OK);
	}

	/* If required, check validation of value */
	if (CATALOG_IsValidationRequeired(prop_num) == XTRUE)
	{
		stat = CATALOG_IsLegalPropNumber(cat_handle,prog_handle,prop_num,val,&is_legal);
		if( (stat == XSTATUS_OK) && (is_legal == XFALSE) )
		{
			stat = XCATALOG_ERR_INVALID_PARAMS;
		}
		XERR_GO(stat == XSTATUS_OK);
	}



	LOCK_XCATALOG(stat, cat_handle, is_lock);	XERR_GO(stat == XSTATUS_OK);

	switch(prop_num)
	{
        case E_XCATALOG_PROP_PROGRAM_ID:
            stat = E_CATALOG_CANT_SET_PROP;
            break;

        case E_XCATALOG_PROP_RECORD_STATE:
			XDEBUG_HIGH_REPORT_2(0u,
					"prog_handle = %d, record_state = %s", prog_handle, TYPE2STR_RecordState(val));
			if ( ((XUCHAR)val == E_RECORD_STATE_STOPPED) || ((XUCHAR)val == E_RECORD_STATE_STOPPING) )
			{
				XDEBUG_ASSERT_ZERO ("Can't set the PROP_RECORD_STATE to STOPPING or to STOPPED");
			}
			break;
		case E_XCATALOG_PROP_INTERNAL_RECORD_STATUS:
			XDEBUG_HIGH_REPORT_2(0u,
					"prog_handle = %d, record_internal_state = %s",prog_handle,  TYPE2STR_RecordInternalState(val));
			break;
		case E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT:
		case E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY:
		case E_XCATALOG_PROP_RB_BOOKING_STATUS:
		case E_XCATALOG_PROP_EVENT_STATUS:
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_BOOKING_STATUS, &old_booking_stat);
			XERR_GO(stat == X_OK);
			break;

		case E_XCATALOG_PROP_PRIORITY:
			/* Check if priority is within the client limits */
			stat = CATALOG_CheckPriorityBoundaries(cat_handle, val);
			XERR_GO(stat == X_OK);
			break;

		case E_XCATALOG_PROP_DISK_QUOTA_ID:
			stat = CATALOG_SetDiskQuotaId(cat_handle, prog_handle, val);
			XERR_GO(stat == X_OK);
			break;

		case E_XCATALOG_PROP_SAVE_FROM_RB_EXTENT:
			/* We do not want anyone to set E_XCATALOG_PROP_SAVE_FROM_RB_EXTENT prop (only get)*/
			XDEBUG_WARNING_0( 0u, "Tries to set E_XCATALOG_PROP_SAVE_FROM_RB_EXTENT");
			XERR_AB(prop_num != E_XCATALOG_PROP_SAVE_FROM_RB_EXTENT);
			break;

        default:
            break;
    }

    /*check if some things need to be updated*/
	stat = XCATALOG_GetPropU8(cat_handle, prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, &updates);
	XERR_GO(stat == X_OK);
	is_temp = (XBOOL)UPDATE_IS_TEMP(updates);

    /* Set the required flags in the updates bitmask */
    if (CATALOG_IsSetUpdates(prop_num)) {
        stat = CATALOG_setRequiredUpdates(prop_num, val, &updates);
		XERR_GO(stat == X_OK);
    }
    /* Store the old value before we change it */
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, prop_num, &old_val);
	if(stat != X_OK)
	{	/* When a property is not initialized (on the first set) set default to zero */
		old_val = 0;
		stat = X_OK;
	}

#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined (XTVSER_CONFIG_PROJECT_MOR)	/*In Sky+ STB's we want to reduce the memory allocated to the DB*/
	if ((prop_num != E_XCATALOG_PROP_PED) &&
		(prop_num != E_XCATALOG_PROP_PECM_STATE) &&
#ifdef ROLLBACK_SUPPORT
		(prop_num != E_XCATALOG_PROP_LOCAL_RECORD_TIME) &&
#endif
		(prop_num != E_XCATALOG_PROP_RETRY_TIME))
	{
#elif defined (XTVSER_CONFIG_PROJECT_DIRECTV)
	if ((prop_num != E_XCATALOG_PROP_ADDED_AS_LINKED)&&(prop_num != E_XCATALOG_PROP_LINK_ID))
	{
#endif
		/* change value in DB */
		stat = XCATALOG_GetPropertyInfo(cat_handle, prop_num, &prop_size, &prop_type);	XERR_GO(stat == X_OK);
		stat = XINFO_Write_Prop_Num (cat_handle, prog_handle, prop_num, val);			XERR_GO(stat == X_OK);
		/* add the update to the ppvr db here*/

		/*update to ppvrdb if the old value and new value are different*/
#ifdef XTVSER_FEATURE_EMD_SUPPORT
		if ((stat == X_OK) && (old_val != val))
			CATALOG_PropertyUpdatePPVRDB(cat_handle,prog_handle,prop_num, &val);

#endif

#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined(XTVSER_CONFIG_PROJECT_MOR)
	}
#elif defined(XTVSER_CONFIG_PROJECT_DIRECTV)
	}
#endif

    if (CATALOG_IsSetUpdates(prop_num))
	{
		/*move under ppvr define*/
#ifdef XTVSER_FEATURE_EMD_SUPPORT
		/*read the old value in case of ppvr*/
		/*get the old value of updates*/
		XUCHAR	old_updates = UPDATE_DEFAULT;	/*updates need to be done to catalog*/
		stat = XCATALOG_GetPropU8(cat_handle, prog_handle, prop_num, &old_updates);
#endif
        stat = XINFO_Write_Prop_Num (cat_handle, prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, updates);
	/* add the update to the ppvr db here*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
		if ((stat == X_OK) && ( old_updates != updates ))
			CATALOG_PropertyUpdatePPVRDB( cat_handle,prog_handle,E_XCATALOG_PROP_UPDATES_TEMPORARY , &updates);
#endif
		XERR_GO(stat == X_OK);
	}
    /* Update PSC modules about the change */
    if (CATALOG_IsPscUpdateNeeded(prop_num))
	{
        stat = CATALOG_handlePropertyUpdate(cat_handle, prog_handle, prop_num, val, old_val, is_temp);
		XERR_GO(stat == X_OK);
    }

	/* Update the new event statuses if needed */
	if ( (prop_num == E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY) ||
		 (prop_num == E_XCATALOG_PROP_RB_BOOKING_STATUS) ||
		 (prop_num == E_XCATALOG_PROP_EVENT_STATUS)||
         (prop_num == E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT))
	{
		stat = CATALOG_SetNewScheduledEventStatus(cat_handle, prog_handle, old_booking_stat);
		XERR_GO(stat == X_OK);
	}


    /* SARA: We do the commit here because it might affect the current filter and remove the program from it. */
    /* if not temp item, needs to commit any action*/
    if ( (is_temp == XFALSE) && (do_commit == XTRUE) ){
        if (CATALOG_IsCommitSort(prop_num)) {
            stat = CATALOG_CommitItem (cat_handle, prog_handle, E_COMMIT_CHANGE_SORT);
			XERR_GO(stat == X_OK);
        }
        /*since we don't support this difference between filter and sort
			at the moment, in both cases it will be change sort*/
        else if (CATALOG_IsCommitFilter(prop_num)) {
            stat = CATALOG_CommitItem (cat_handle, prog_handle, E_COMMIT_CHANGE_SORT);
			XERR_GO(stat == X_OK);
        }
    }

    /* notify clients property has changed */
	XDEBUG_HIGH_REPORT_5(0u,
					"prog_handle=%d, notifing this prop=%s=%d, chnaged from old_val=0x%x, to new_val=0x%x.",
					prog_handle, TYPE2STR_Xprop(prop_num), prop_num, old_val, val);

	switch(prop_type)
	{
		case E_XPROP_TYPE_UCHAR:
			is_changed = (XBOOL)((*(XUCHAR*)(&old_val)) != val);
			break;

		case E_XPROP_TYPE_CHAR:
			is_changed = (XBOOL)((*(XCHAR*)(&old_val)) != val);
			break;

		case E_XPROP_TYPE_SHORT :
			is_changed = (XBOOL)((*(XSHORT*)(&old_val)) != val);
			break;

		case E_XPROP_TYPE_USHORT :
			is_changed = (XBOOL)((*(XUSHORT*)(&old_val)) != val);
			break;

		default :
			is_changed = (XBOOL)(old_val != val);
	}

	stat = CATALOG_notifyPropertyChanged(cat_handle, prog_handle, prop_num, is_changed);
	XERR_GO(stat == X_OK);

    /* if this is a bitmask - then we should send notification also for the individual bits that were set */
	/* we do not care about the state of the next line */
	CATALOG_notifyBitsOfPropertyChanged(cat_handle, prog_handle, prop_num,val, old_val);

    if (prop_num == E_XCATALOG_PROP_FG_DEST_ID)
	{	/* E_XCATALOG_PROP_STRATEGY_FOREGROUND is a virtual prop maintained in E_XCATALOG_PROP_FG_DEST_ID, */
		/* so we need to notify the clients it has changed too */
        stat = CATALOG_notifyPropertyChanged(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_FOREGROUND, XTRUE);
		XERR_GO(stat == X_OK);
		stat = CATALOG_notifyPropertyChanged(cat_handle, prog_handle, E_XCATALOG_PROP_FG_DEST_XLOCATOR, XTRUE);
		XERR_GO(stat == X_OK);
    }

#ifdef XTVSER_CONFIG_PROJECT_FOXTEL_GP
	if (prop_num == E_XCATALOG_PROP_RENTAL_PERIOD)
	{	/* E_XCATALOG_PROP_RENTAL_GRACE_PERIOD is calculated from E_XCATALOG_PROP_RENTAL_PERIOD. */
		/* When the RENTAL is changed, grace period should change accordingly	*/
		XDEBUG_HIGH_REPORT_1(0u, "RF@NDS: New rental period: %d", val);
		stat = CATALOG_notifyPropertyChanged(cat_handle, prog_handle, E_XCATALOG_PROP_RENTAL_GRACE_PERIOD, XTRUE);
		XERR_GO(stat == X_OK);
	}
#endif

    /* Save action for journaling */

	stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);
    XERR_GO(stat == X_OK);

    CATALOG_DEBUG_SaveAction(prog_id, cat_handle, E_XCATALOG_JOURNAL_ACTION_MODIFY, prop_num);


	XDEBUG_EXIT_POINT;
	UNLOCK_XCATALOG(temp_stat, cat_handle, is_lock);
	stat = (stat == XSTATUS_OK) ? temp_stat : stat;
    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetPropBool(_in_ XCATHANDLE     cat_handle,
									 _in_ XPROGHANDLE prog_handle,
									 _in_ XCATALOG_PROP     prop_num,
									 _in_ XBOOL         val)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SetPropBool)

	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;	/*catalog lock status*/
	XBOOL is_psc = XFALSE;
	XBOOL is_temp = XFALSE;
	XPVR_DEST_ID dest_id = XPVR_DEST_ID_ILLEGAL;
	XPVR_DEST_ID old_dest_id = XPVR_DEST_ID_ILLEGAL;

#ifdef XTVSER_FEATURE_EMD_SUPPORT
    XBOOL old_val=XFALSE;
#endif
	stat = PSC_GetFatalError();

	/*lock catalog*/

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}


#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	MACRO_ROUTER_SET(Bool,val,XTRUE)
#endif

	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}

#ifdef XTVSER_FEATURE_EMD_SUPPORT
    /* Do not update to DP for dp->xtv synchronisation */
    if(CATALOG_IsDPSyncInProgress())
    {
        stat =  XCATALOG_GetPropBool(cat_handle,prog_handle,prop_num,&old_val);
        if (stat == X_OK && old_val == val)
        {
            /* unlock catalog */
            if (cat_lock_stat == X_OK)
                cat_lock_stat = XCATALOG_Unlock (cat_handle);

            if ((cat_lock_stat != X_OK) && (stat == X_OK))
                stat = cat_lock_stat;

            return stat;
        }
    }
#endif


	if ((stat==X_OK) && (CATALOG_IsWriteProtect(prop_num))) {
		stat=CATALOG_IsPscCatalog(cat_handle, &is_psc);
		if ((stat==X_OK) && (!is_psc)) {
			stat=E_CATALOG_CANT_SET_PROP;
		}
	}

	if (prop_num==E_XCATALOG_PROP_STRATEGY_FOREGROUND && stat==X_OK) {
		if (val==XFALSE) {
			/*this is a virtual prop, when the EPG set it to XFALSE, that means preforming FG 2 BG
			so we set the TEMP_BG flag and wait until finishProcess(do_commit == true) to set the DEST_ID to illegal */
			stat = CATALOG_IsTempItem (cat_handle, prog_handle, &is_temp);
			if ((stat == X_OK) && (is_temp == XFALSE)) {
				stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_IS_TEMP_BACKGROUND, XTRUE, XTRUE);
			}
		}
		else {
			/* get the destination id for that FG recording */
			stat = CATALOG_GetFirstDestIDOfClient(cat_handle, &dest_id);
			if (stat==X_OK) {
				stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_FG_DEST_ID, &old_dest_id);
			}
			/* allow to make a recording as FG only if not already set as FG to another destination */
			if ((stat == X_OK) &&
				((old_dest_id == dest_id) || (old_dest_id == XPVR_DEST_ID_ILLEGAL) || (old_dest_id == XPVR_DEST_ID_ANY)||(dest_id == XPVR_DEST_ID_ANY))) {
#ifdef XTVSER_CONFIG_SYSTEM_TYPE_DUAL_DECODE
					if (old_dest_id == XPVR_DEST_ID_ILLEGAL) {
						XDEBUG_ASSERT_ZERO ("cannot change BG recording to FG in DD platform");
						stat = E_CATALOG_CANT_SET_PROP;
					}
#else
					stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_FG_DEST_ID, dest_id, XFALSE);
#endif
				} else {
					if (stat == X_OK) {
						XDEBUG_ASSERT_ZERO("It is not allowed to change foreground destination");
						stat=E_CATALOG_CANT_SET_PROP;
					}
				}
		}
	}
	else if (prop_num==E_XCATALOG_PROP_STRATEGY_BACKGROUND && stat==X_OK) {
		XDEBUG_ASSERT_ZERO("It is not allowed to set E_XCATALOG_PROP_STRATEGY_BACKGROUND.");
	}
	else {
		if (stat == X_OK) {
			stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle, prop_num, val, XTRUE);
		}
	}

    /* unlock catalog */
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	if (stat != X_OK)
		XDEBUG_HIGH_REPORT_2(0u,"error setting prop no %d to val %d", prop_num, val);


	return CATALOG_DEBUG_RETURN (stat);
}


/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetPropBooleanInternal(XCATHANDLE cat_handle _in_,
											   XPROGHANDLE prog_handle _in_,
											   XCATALOG_PROP prop_num _in_,
											   XBOOL val _in_,
											   XBOOL do_commit _in_)
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetPropBooleanInternal)

	XSTATUS stat;
	XSTATUS	temp_stat = XSTATUS_OK;
	XBOOL	is_lock = XFALSE;
	XBOOL	isLegal = XFALSE;			/* is val to set is legal */
	XBOOL	is_temp = XFALSE;			/*is program temporary*/
	XULONG	old_val = 0;
	XUCHAR	updates = UPDATE_DEFAULT;	/*updates need to be done to catalog*/
	XULONG	old_booking_stat;
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	MACRO_ROUTER_SET(Bool,val,do_commit)
#endif

   	/* Can not set properties that are not implemented */
	if (CATALOG_IsNotImplemented(prop_num) == XTRUE)
	{
		stat = XCATALOG_ERR_CANT_SET_PROP;
		CATALOG_DEBUG_PRINT_CATALOG_INFO(cat_handle,XTRUE);
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
			"Can't set property that is not implemented, number = %d", prop_num);
		XERR_AB(stat == X_OK);
	}

	/* Virtual properties are not allowed to be set */
#ifndef SET_NEW_STATUS_PROPERTIES
	if ( (CATALOG_IsVirtual(prop_num) == XTRUE) &&
		 (CATALOG_IsPdlTreat(cat_handle,prog_handle,prop_num) == XFALSE) )
#else /* SET_NEW_STATUS_PROPERTIES */
	if ( (CATALOG_IsVirtual(prop_num) == XTRUE) )
#endif /* SET_NEW_STATUS_PROPERTIES */
	{
		stat = XCATALOG_ERR_CANT_SET_PROP;
		CATALOG_DEBUG_PRINT_CATALOG_INFO(cat_handle,XTRUE);
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
			"Can't set property a virtual property, number = %d", prop_num);
		XERR_AB(stat == X_OK);
	}

	/* If required, check validation of value */
	if (CATALOG_IsValidationRequeired(prop_num) == XTRUE)
	{
		stat = CATALOG_IsLegalPropBoolean(cat_handle,prog_handle,prop_num,val,&isLegal);
		if((stat == X_OK) && (isLegal == XFALSE)){
			stat = XCATALOG_ERR_INVALID_PARAMS;
		}
		XERR_GO(stat == X_OK);
	}



	LOCK_XCATALOG(stat, cat_handle, is_lock);		XERR_GO(stat == XSTATUS_OK);

	/*  prop E_XCATALOG_PROP_STRATEGY_FOREGROUND is NOT held in the DB, when PSC clients call get/set on this prop, */
	/*  the PSC returns/updates E_XCATALOG_PROP_FG_DEST_ID value (which is kept in the DB) */
	XDEBUG_ASSERT (prop_num != E_XCATALOG_PROP_STRATEGY_FOREGROUND);

	if ( (prop_num == E_XCATALOG_PROP_REVIEW_BUFFER) ||
		 (prop_num == E_XCATALOG_PROP_SAVE_FROM_RB) )
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_BOOKING_STATUS, &old_booking_stat);
		XERR_GO(stat == X_OK);
	}

	/*check if some things need to be updated*/
	stat = XCATALOG_GetPropU8 (cat_handle, prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, &updates);
	XERR_GO(stat == X_OK);
	is_temp = (XBOOL)UPDATE_IS_TEMP (updates);

	/* Store the old value before we change it */
	if (CATALOG_IsPscUpdateNeeded(prop_num))
	{
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle, prop_num, (XBOOL*)&old_val);
		XERR_GO(stat == X_OK);
	}

#ifdef  XTVSER_CONFIG_PROJECT_DIRECTV
		if  (prop_num != E_XCATALOG_PROP_STRATEGY_SERIES )
		{
#endif
			/************************************/


#ifdef XTVSER_FEATURE_EMD_SUPPORT
			/*get the old value for ppvrdb*/
			XBOOL old_bool_value;
			stat = XCATALOG_GetPropBool (cat_handle, prog_handle, prop_num, (XBOOL*)&old_bool_value);
			/************************************/
			/* change value in DB */
#endif

			stat = XINFO_Write_Prop_Bool (cat_handle, prog_handle, prop_num, val);

#ifdef XTVSER_FEATURE_EMD_SUPPORT
			/* add the update to the ppvr db here*/
			if ((stat == X_OK) && ( val != old_bool_value ))
				CATALOG_PropertyUpdatePPVRDB( cat_handle,prog_handle,prop_num, &val);
#endif

			XERR_GO(stat == X_OK);

#ifdef  XTVSER_CONFIG_PROJECT_DIRECTV
		}
#endif

		/* Update PSC modules about the change */
		if (CATALOG_IsPscUpdateNeeded(prop_num))
		{
			stat = CATALOG_handlePropertyUpdate(cat_handle, prog_handle, prop_num, val, old_val, is_temp);
			XERR_GO(stat == X_OK);
		}

		/* Update the new event statuses if needed */
		if ( (prop_num == E_XCATALOG_PROP_REVIEW_BUFFER) ||
			 (prop_num == E_XCATALOG_PROP_SAVE_FROM_RB) )
		{
			stat = CATALOG_SetNewScheduledEventStatus(cat_handle, prog_handle, old_booking_stat);
			XERR_GO(stat == X_OK);
		}

		/* SARA: We do the commit here because it might affect
		the current filter and remove the program from it. */
		/*if not temp item, needs to commit any action*/
		if ( (is_temp == XFALSE) && (do_commit == XTRUE) )
		{
			if (CATALOG_IsCommitSort(prop_num))
			{
				stat = CATALOG_CommitItem (cat_handle, prog_handle, E_COMMIT_CHANGE_SORT);
				XERR_GO(stat == X_OK);
			}
			/*since we don't support this diffrence between filter and sort
			at the moment, in both cases it will be change sort*/
			else if (CATALOG_IsCommitFilter(prop_num))
			{
				stat = CATALOG_CommitItem (cat_handle, prog_handle, E_COMMIT_CHANGE_SORT);
				XERR_GO(stat == X_OK);
			}
		}

	/* notify clients property has changed */
	stat = CATALOG_notifyPropertyChanged(cat_handle, prog_handle, prop_num, XTRUE);
	XERR_GO(stat == X_OK);

    /* Save action for journaling */
	stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);
    XERR_GO(stat == X_OK);

	CATALOG_DEBUG_SaveAction(prog_id, cat_handle, E_XCATALOG_JOURNAL_ACTION_MODIFY, prop_num);


	XDEBUG_EXIT_POINT;
	UNLOCK_XCATALOG(temp_stat, cat_handle, is_lock);		/* unlock catalog */
	stat = (stat == XSTATUS_OK) ? temp_stat : stat;
    return CATALOG_DEBUG_RETURN (stat);

}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetPropChar(
									 _in_ XCATHANDLE     cat_handle,
									 _in_ XPROGHANDLE prog_handle,
									 _in_ XCATALOG_PROP prop_num,
									 _in_ XUCHAR         val)
{
	/*TBD- rewrite this function:
	- Check property size is UCHAR.
	- Navigate all XUCHAR properties from XCATALOG_GetPropNumber to this function */

	return XCATALOG_SetPropNumber (cat_handle,
		prog_handle, prop_num, (XULONG) val);
}
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetPropShort(
									  _in_ XCATHANDLE     cat_handle,
									  _in_ XPROGHANDLE prog_handle,
									  _in_ XCATALOG_PROP prop_num,
									  _in_ XUSHORT         val)
{
	/*TBD- rewrite this function:
	- Check property size is USHORT.
	- Navigate all XUSHORT properties from XCATALOG_GetPropNumber to this function */

	return XCATALOG_SetPropNumber (cat_handle,
		prog_handle, prop_num, (XULONG) val);

}
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetPropLong(
									 _in_ XCATHANDLE     cat_handle,
									 _in_ XPROGHANDLE prog_handle,
									 _in_ XCATALOG_PROP prop_num,
									 _in_ XULONG         val)
{
	/*TBD- rewrite this function:
	- Check property size is XULONG.
	- Navigate all XULONG properties from XCATALOG_GetPropNumber to this function */

	return XCATALOG_SetPropNumber (cat_handle,
		prog_handle, prop_num, val);

}
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetPropXI64(
									 _in_ XCATHANDLE	cat_handle,
									 _in_ XPROGHANDLE	prog_handle,
									 _in_ XCATALOG_PROP prop_num,
									 _in_ XI64*	pVal	 /* \XRPC IN */)
{
	XSTATUS stat;
	XCATHANDLE temp_cat_handle;

	stat = X_OK;
	temp_cat_handle = XCATHANDLE_ILLEGAL;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	MACRO_ROUTER_SET(XI64,pVal,XTRUE)
#endif

	temp_cat_handle = cat_handle;

	if (stat == X_OK) {
		stat = CATALOG_SetPropXI64Internal (temp_cat_handle, prog_handle, prop_num, pVal, XTRUE);
	}

	return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetPropXI64Internal(
									 _in_ XCATHANDLE	cat_handle,
									 _in_ XPROGHANDLE	prog_handle,
									 _in_ XCATALOG_PROP prop_num,
									 _in_ XI64*	pVal,	 /* \XRPC IN */
									 _in_ XBOOL do_commit)
{
	//TBD- use a generic function to deal with all properties, in order to avoid duplication of code.
	XDEBUG_DEFINE_FUNC(CATALOG_SetPropXI64Internal)

	XSTATUS stat = X_OK; /*function status*/
	XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
    XBOOL is_temp = XFALSE;           /*is program temporary*/
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;


#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	MACRO_ROUTER_SET(XI64,pVal,do_commit)
#endif

    /* Can not set properties that are not implemented */
	if( (stat == X_OK) && (CATALOG_IsNotImplemented(prop_num) == XTRUE) ){
		stat = XCATALOG_ERR_CANT_SET_PROP;
		CATALOG_DEBUG_PRINT_CATALOG_INFO(cat_handle,XTRUE);
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
			"Can't set property that is not implemented, number = %d",prop_num);
		XDEBUG_ASSERT_ZERO("can't set property that is not implemented");
	}

	/* Virtual properties can not be set */
	if( (stat == X_OK) && (CATALOG_IsVirtual(prop_num) == XTRUE) ){
		stat = XCATALOG_ERR_CANT_SET_PROP;
		CATALOG_DEBUG_PRINT_CATALOG_INFO(cat_handle,XTRUE);
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
			"Can't set a virtual property, number = %d",prop_num);
		XDEBUG_ASSERT_ZERO("can't set a virtual property");
	}

	/* If required, check validation of value */
	if( (stat == X_OK) && (CATALOG_IsValidationRequeired(prop_num) == XTRUE) ){
		/* Currently there are no XI64 properties that should be check for legality */
		stat = XCATALOG_ERR_CANT_SET_PROP;
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
			"No validation info for this property, number = %d",prop_num);
		XDEBUG_ASSERT_ZERO("No validation info for property");
	}



	/*lock catalog*/
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}

	/* Write property in db */
	if (stat == X_OK)
		stat = XINFO_Write_Prop_XI64(cat_handle, prog_handle,
		prop_num, pVal);
	/* add the update to the ppvr db here*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
	if (stat == X_OK)
		CATALOG_PropertyUpdatePPVRDB( cat_handle,prog_handle,prop_num, pVal);
#endif

	if (stat == X_OK) {
		stat = XCATALOG_GetPropBool (cat_handle,
			prog_handle, E_XCATALOG_PROP_TEMP, &is_temp);
	}

	/* We do the commit here because it might affect
	the current filter and remove the program from it. */
	/*if not temp item, needs to commit any action*/
	if ((stat == X_OK) && (is_temp == XFALSE) && (do_commit == XTRUE)) {
		if (CATALOG_IsCommitSort(prop_num)) {
			stat = CATALOG_CommitItem (cat_handle,
				prog_handle, E_COMMIT_CHANGE_SORT);
		}
		/*since we don't support this difference between filter and sort
		at the moment, in both cases it will be change sort*/
		else if (CATALOG_IsCommitFilter(prop_num)) {
			stat = CATALOG_CommitItem (cat_handle,
				prog_handle, E_COMMIT_CHANGE_SORT);
		}
	}

	/* notify clients property has changed */
	if (stat == X_OK) {
		stat = CATALOG_notifyPropertyChanged(cat_handle, prog_handle, prop_num,XTRUE);
	}

    /* Save action for journaling */
    if (stat == X_OK) {
		stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);
    }

	if(stat == X_OK) {
		CATALOG_DEBUG_SaveAction(prog_id, cat_handle, E_XCATALOG_JOURNAL_ACTION_MODIFY, prop_num);
	}

	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropData(XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle,
									 XCATALOG_PROP prop_num,
									 XDATA *data)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetPropData)

	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
	XCHAR	*input_buffer;
	XCHAR	*output_buffer;
	XULONG	size_aligned;
	XULONG	enc_size;
	VERIFIER_OPERATION_CRYPTO_KEY_DATA	crypto_data;
	XCDATA	temp_data={XNULL, 0};
    XUCHAR  unused=0;
	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	MACRO_ROUTER_GET(Data,data)
#endif
	/*lock catalog*/
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}

/* When reading extended event info property, if length is stored in separate property,
	then use it before calling XINFO layer*/
#ifdef E_XCATALOG_PROP_EXTENDED_EVENT_INFO_LENGTH
		if((stat == X_OK) && (prop_num == E_XCATALOG_PROP_EXTENDED_EVENT_INFO))
		{
			stat = XCATALOG_GetPropShort(cat_handle, prog_handle, E_XCATALOG_PROP_EXTENDED_EVENT_INFO_LENGTH, &data->length);
		}
#endif

	if( (stat == X_OK) && (prop_num == E_XCATALOG_PROP_CONTENT_ID)) {

		stat = XCATALOG_GetPropShort(cat_handle, prog_handle, E_XCATALOG_PROP_CONTENT_ID_LENGTH, &data->length);

	} else if ( (stat == X_OK) && (prop_num == E_XCATALOG_PROP_GROUP_ID) ) {

		stat = XCATALOG_GetPropShort(cat_handle, prog_handle, E_XCATALOG_PROP_GROUP_ID_LENGTH, &data->length);
	}

    if((stat == X_OK) && (prop_num == E_XCATALOG_PROP_PARENT_GROUP_ID)) {
        stat = XCATALOG_GetPropShort(cat_handle, prog_handle, E_XCATALOG_PROP_PARENT_GROUP_ID_LENGTH, &data->length);
    }

	if( (stat == X_OK) && (prop_num == E_XCATALOG_PROP_LICENSE_BLOB)) {

		stat = XCATALOG_GetPropShort(cat_handle, prog_handle, E_XCATALOG_PROP_LICENSE_BLOB_LENGTH, &data->length);

	} else if ( (stat == X_OK) && (prop_num == E_XCATALOG_PROP_SUB_LICENSE_BLOB) ) {

		stat = XCATALOG_GetPropShort(cat_handle, prog_handle, E_XCATALOG_PROP_SUB_LICENSE_BLOB_LENGTH, &data->length);
	} else if ( (stat == X_OK) && (prop_num == E_XCATALOG_PROP_CONTENT_INSTANCE_ID) ) {
		stat = XCATALOG_GetPropShort(cat_handle, prog_handle, E_XCATALOG_PROP_CONTENT_INSTANCE_ID_LENGTH, &data->length);
	}



	switch (prop_num) {
	case E_XCATALOG_PROP_CA_SERV_DATA:
		/* For ca related information - go to ppv manager table */
		if (stat == X_OK) {
			stat = PSCCA_GetCaHandle (cat_handle,
				prog_handle, data);
		}
		break;

	case E_XCATALOG_PROP_FG_DEST_XLOCATOR:
		{
			XULONG destId = XPVR_DEST_ID_ILLEGAL;

			if (stat==X_OK)
				stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
				E_XCATALOG_PROP_FG_DEST_ID, &destId);

			if (destId == XPVR_DEST_ID_ILLEGAL || stat != X_OK)
				data->length = 0;
			else {
				if (stat==X_OK)
					stat = XCATALOG_ConvertDestIdToDestLocator(destId, (XLOCATOR*)(data->data));

				if (stat==X_OK)
					data->length = sizeof (XLOCATOR);
			}
		}
		break;

	/* if we are reading extended event info of 4 kbytes then we need to read two properties */
#ifdef XTVSER_CONFIG_EXTENDED_EVENT_INFO_4KBYTES
	case E_XCATALOG_PROP_EXTENDED_EVENT_INFO:
		{
			stat = CATALOG_Get4KBExtendedEventInfo(cat_handle, prog_handle, data);
		}
		break;
#endif


#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined (XTVSER_CONFIG_PROJECT_MOR)	/*In Sky+ STB's we want to reduce the memory allocated to the DB*/
	case E_XCATALOG_PROP_REASON_TEXT:
		data->length = 0;
		break;
#endif


	default:
		if (stat == X_OK) {


			/* Can not get properties that are not implemented */
			if(CATALOG_IsNotImplemented(prop_num) == XTRUE){
				stat = CATALOG_GetNotImpPropData(cat_handle, prog_handle,
					prop_num, data);
			}

			/* Virtual properties retrieval */
			else if(CATALOG_IsVirtual(prop_num)== XTRUE){
				stat = CATALOG_CalcVirtualPropData(cat_handle, prog_handle,
					prop_num, data);
			}
			/* For all other properties - read directly from DB */
			else{

				if(stat ==X_OK)
				{
					if(prop_num!=E_XCATALOG_PROP_VIEWED_STATUS)
					{
						stat = XINFO_Read_Prop_Data(cat_handle, prog_handle, prop_num, data);
					}
#ifdef XTVSER_FEATURE_EMD_SUPPORT
					else if (CATALOG_IsDPSyncInProgress()==XTRUE )
					{
						stat = XINFO_Read_Prop_Data(cat_handle, prog_handle, prop_num, data);
					}
#endif
                                        else
					{
						/* 22032013: Change done for MRDVR CD:Bill On View Start */
						/* If the property is encrypted */

						XDEBUG_LOW_REPORT_1 (0u, " GETTT prop:%d is encrypted", prop_num);
						if(((data->length)% CA_SIZE_ALIGNMENT)==0)
							size_aligned = data->length;
						else
						size_aligned = (data->length+(CA_SIZE_ALIGNMENT-(data->length%CA_SIZE_ALIGNMENT)));

						input_buffer = xcalloc(size_aligned, 1);

						if(input_buffer==XNULL)
						{
							stat = XSTATUS_ERROR;
						}
						output_buffer = xcalloc(size_aligned, 1);
						if(output_buffer==XNULL)
						{
							stat = XSTATUS_ERROR;
						}

						XDEBUG_LOW_REPORT_3 ( 0u, "InputBuffer:%d OutputBuffer:%d size_aligned:%d", input_buffer, output_buffer, size_aligned );

						if(stat==X_OK)
						{
							temp_data.data = input_buffer;
							temp_data.length = size_aligned;
							stat = XINFO_Read_Prop_Data(cat_handle, prog_handle, prop_num, &temp_data);
						}

						if(stat==X_OK)
						{
							crypto_data.key_type = VERIFIER_OPERATION_CRYPTO_KEY_TYPE_INDEX;
                            crypto_data.key_length = sizeof(XUCHAR);
                            crypto_data.key_data = (XUCHAR *)&unused;
                            enc_size = size_aligned;


							stat = XMW_PerformVerifierOperation(
												VERIFIER_OPERATION_TYPE_DECRYPT,
												&crypto_data,
												input_buffer,
												size_aligned,
												output_buffer,
												&enc_size );

							XDEBUG_LOW_REPORT_5 (0u, "input_buffer:%x output_buffer:%x size_aligned:%d enc_size:%d stat:%d",
											input_buffer,
											output_buffer,
											size_aligned,
											enc_size,
											stat);
						}

						if(stat==X_OK)
						{
							memcpy (data->data, output_buffer, data->length );
						}
						if(input_buffer!=XNULL)
						{
							xcfree (input_buffer);
						}

						if(output_buffer!=XNULL)
						{
							xcfree (output_buffer);
						}
						XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
					}
				}
			}
		}
		break;
	}

	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	return CATALOG_DEBUG_RETURN (stat);
}


/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropString(XCATHANDLE cat_handle,
									   XPROGHANDLE prog_handle,
									   XCATALOG_PROP prop_num,
									   XUCHAR *str)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetPropString)

	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
    XDEVMAN_LOGICAL_DEVICE_HANDLE devices_handle[XDEVMAN_MAX_DEVICES];
    XUSHORT   devices_num;
    XDATA dev_val;
    XUCHAR disk_id[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN];
    XULONG capable_check;
	int i;
#endif

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	MACRO_ROUTER_GET(String,str)
#endif
	/*lock catalog*/
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}

	if (stat == X_OK) {

		/* Can not get properties that are not implemented */
		if(CATALOG_IsNotImplemented(prop_num) == XTRUE){
			stat = CATALOG_GetNotImpPropString(cat_handle, prog_handle,
				prop_num, str);
		}

		/* Virtual properties retrieval */
		else if(CATALOG_IsVirtual(prop_num)== XTRUE){
			stat = CATALOG_CalcVirtualPropString(cat_handle, prog_handle,
				prop_num, str);
		}
		/* For all other properties - read directly from DB */
		else
		{
			stat = XINFO_Read_Prop_Str(cat_handle, prog_handle,
				prop_num, str);
		}
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
        if(stat == X_OK)
		{
            if((prop_num == E_XCATALOG_PROP_UNIQUE_DISK_ID) && ( strcmp((char *)str,"") == 0))
			{
               // printf("\n cat_handle =%d, prog_handle =%d,str =[%s] \n",cat_handle,prog_handle,str);
                stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, devices_handle,&devices_num);
               // printf("\n devices_num =%d, stat =%d\n",devices_num,stat);
	            for(i = 0; ( (i<devices_num) && (!stat));i++)
	            {
	                dev_val.data = (XUCHAR *)&capable_check;
		            dev_val.length = sizeof(XULONG);
		            stat = XDEVMAN_GetLogicalDeviceProp(devices_handle[i],XDEVMAN_LOGICAL_DEVICE_PROP_CAPABILITIES_FLAG,&dev_val);
		          //  printf("\n Capability flag = %d, stat= %d \n",capable_check,stat);
		            if((stat == X_OK) && (((capable_check) & XDEVMAN_LD_CAPABILITY_PVR) != 0))
		            {
		                dev_val.data = disk_id;
			            dev_val.length = XDEVMAN_MAX_UNIQUE_DISK_ID_LEN;
			            stat = XDEVMAN_GetLogicalDeviceProp(devices_handle[i],XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID,&dev_val);
				//  printf ( "\n disk_id = %s, stat = %d \n", disk_id,stat );
			            break;
		            }

	            }
			//	printf ( " \n %d >stat = %d\n", __LINE__, stat  );
                if(stat == X_OK){
                    stat = XCATALOG_SetPropString(cat_handle, prog_handle,E_XCATALOG_PROP_UNIQUE_DISK_ID, disk_id);
                 //   printf("\n cat_handle =%d, prog_handle =%d,Disk_Label Id %s \n",cat_handle,prog_handle,disk_id);
                }
                if(stat == X_OK){
                    stat = XINFO_Read_Prop_Str(cat_handle, prog_handle,
				            prop_num, str);
                 //   printf("\n cat_handle =%d, prog_handle =%d,string = [%s] \n",cat_handle,prog_handle,str);
                 }


            }
        }
#endif
	}

	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	return CATALOG_DEBUG_RETURN (stat);
}



/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropNumber(XCATHANDLE cat_handle,
									   XPROGHANDLE prog_handle,
									   XCATALOG_PROP prop_num,
									   XULONG *val)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetPropNumber)

	XSTATUS stat = X_OK;    /* function return status */
	XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
	XDATA xca_handle;    /* Handle to ca record */

	/* temporary - for memory allocation */
	XUCHAR temp_arr[XCA_SERV_DATA_MAX_LEN];


	/* temporary - for reading ca expiration time */
    XTIME temp_time = XTIME_NULL;

    XUSHORT short_val = 0;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
     MACRO_ROUTER_GET(Number,val)
#endif
    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    switch (prop_num) {
        /* For ca related information - go to ppv manager table */
    case E_XCATALOG_PROP_CA_SERV_DATA_LENGTH:
        if (stat == X_OK) {
			xca_handle.data = temp_arr;

            stat = PSCCA_GetCaHandle (cat_handle, prog_handle,
				&xca_handle);
            short_val = xca_handle.length;
            /* WORKAROUND for db problem - sending short ptr */
            memcpy (val, &short_val, sizeof(XUSHORT));
        }
        break;
    case E_XCATALOG_PROP_DELETION_TIME_ENDED:
        if (stat == X_OK) {
            stat = PSCCA_GetExpirationDate (cat_handle,
				prog_handle, &temp_time);
        }
        *val = temp_time.time;
        break;
/* ! DEFINED_QUOTAS */

#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined (XTVSER_CONFIG_PROJECT_MOR)	/*In Sky+ STB's we want to reduce the memory allocated to the DB*/
#ifdef ROLLBACK_SUPPORT
	case E_XCATALOG_PROP_LOCAL_RECORD_TIME:
		*val = 0;
		break;
#endif
	case E_XCATALOG_PROP_PED:
		*val = XCATALOG_EXP_DATE_DEFAULT;
		break;
    case E_XCATALOG_PROP_PECM_STATE:
		*((XUCHAR*)val) = (XUCHAR)0;
		break;
	case E_XCATALOG_PROP_RETRY_TIME:
		*val = 0;
		break;
#endif
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	case E_XCATALOG_PROP_ADDED_AS_LINKED:
		*((XUCHAR*)val) = (XUCHAR)0;
		break;
	case E_XCATALOG_PROP_LINK_ID:
		*val = 0;
		break;
#endif
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL_GP
	case E_XCATALOG_PROP_RENTAL_GRACE_PERIOD:
		if (stat == X_OK) {
			stat = XINFO_Read_Prop_Num(cat_handle, prog_handle,
				E_XCATALOG_PROP_RENTAL_PERIOD, val);
		}
		XDEBUG_HIGH_REPORT_2(0u,"RF@NDS: Rental = %d stat = %d\n", *val, stat);

		if (stat == X_OK)
		{
			*val = (*val) * GRACE_FROM_RENTAL ;
		}
		XDEBUG_HIGH_REPORT_2(0u,"RF@NDS: Grace = %d stat = %d\n", *val, stat);
		break;
#endif

    default:
        if (stat == X_OK) {

			/* Can not get properties that are not implemented */
			if(CATALOG_IsNotImplemented(prop_num) == XTRUE){
				stat = CATALOG_GetNotImpPropNumber(cat_handle, prog_handle,
					prop_num, val);
			}
			/* Virtual properties retrieval */
#ifndef SET_NEW_STATUS_PROPERTIES
			else if((CATALOG_IsVirtual(prop_num)== XTRUE)
				&& (CATALOG_IsPdlTreat(cat_handle,prog_handle,prop_num) == XFALSE)){
#else /* SET_NEW_STATUS_PROPERTIES */
			else if(CATALOG_IsVirtual(prop_num)== XTRUE){
#endif /* SET_NEW_STATUS_PROPERTIES */
				stat = CATALOG_CalcVirtualPropNumber(cat_handle, prog_handle,
					prop_num, val);
			}
        /* For all other properties - read directly from DB */
			else{
            stat = XINFO_Read_Prop_Num(cat_handle, prog_handle,
				prop_num, val);
        }
        }
        break;
    }

    /*unlock catalog*/

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropBool(XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle,
									 XCATALOG_PROP prop_num,
									 XBOOL *val)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetPropBool)

	XSTATUS stat = X_OK;    /* function return status */
	XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
	XPVR_DEST_ID destID = XPVR_DEST_ID_ILLEGAL;
	XBOOL	isFG=XFALSE;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	MACRO_ROUTER_GET(Bool,val)
#endif
	/*lock catalog*/
	if (stat == X_OK)
	{
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}
	switch (prop_num) {
	case E_XCATALOG_PROP_STRATEGY_FOREGROUND:
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
			E_XCATALOG_PROP_FG_DEST_ID, &destID);

		if (stat==X_OK && destID == XPVR_DEST_ID_ILLEGAL)
			*val = XFALSE;
		else
			*val = XTRUE;
		break;

	case E_XCATALOG_PROP_STRATEGY_BACKGROUND:
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_FOREGROUND, &isFG);
		/* TODO: need to add checking of is RB strategy */
		if (stat==X_OK && (isFG == XTRUE || CATALOG_IsReviewBuffer(cat_handle,prog_handle)==XTRUE) )
			*val = XFALSE;
		else
			*val = XTRUE;
		break;
#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined(XTVSER_CONFIG_PROJECT_MOR)	/*In Sky+ STB's we want to reduce the memory allocated to the DB*/
	case E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD:
		*val = XFALSE;
		break;
#endif /* XTVSER_CONFIG_PROJECT_SKY_PLUS */

	default:
		if (stat == X_OK) {
            /* Can not get properties that are not implemented */
			if(CATALOG_IsNotImplemented(prop_num) == XTRUE){
				stat = CATALOG_GetNotImpPropBool(cat_handle,prog_handle,prop_num,val);
			}
			/* Virtual properties retrieval */

#ifndef SET_NEW_STATUS_PROPERTIES
			else if((CATALOG_IsVirtual(prop_num)== XTRUE)
				&& (CATALOG_IsPdlTreat(cat_handle,prog_handle,prop_num) == XFALSE)){
#else /* SET_NEW_STATUS_PROPERTIES */
			else if(CATALOG_IsVirtual(prop_num)== XTRUE){
#endif /* SET_NEW_STATUS_PROPERTIES */
				stat = CATALOG_CalcVirtualPropBoolean(cat_handle, prog_handle,
					prop_num, val);
			}
			/* For all other properties - read directly from DB */
			else{
				stat = XINFO_Read_Prop_Bool(cat_handle, prog_handle,
					prop_num, val);
			}
		}
		break;
	}

	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropChar(
									 _in_  XCATHANDLE     cat_handle,
									 _in_  XPROGHANDLE prog_handle,
									 _in_  XCATALOG_PROP prop_num,
									 _out_ XUCHAR         *pVal /* \XRPC OUT */ )
{
	/*TBD- rewrite this function:
		- Check property size is UCHAR.
		- Navigate all XUCHAR properties from XCATALOG_GetPropNumber to this function */
	XULONG temp_value =0;
	XSTATUS status;

	status = XCATALOG_GetPropNumber(cat_handle, prog_handle,prop_num,&temp_value);
	*pVal = (XUCHAR)temp_value;
	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropU8(
									 _in_  XCATHANDLE     cat_handle,
									 _in_  XPROGHANDLE prog_handle,
									 _in_  XCATALOG_PROP prop_num,
									 _out_ uint8_t         *pVal /* \XRPC OUT */ )
{
	/*TBD- rewrite this function:
		- Check property size is UCHAR.
		- Navigate all XUCHAR properties from XCATALOG_GetPropNumber to this function */
	XULONG temp_value =0;
	XSTATUS status;

	status = XCATALOG_GetPropNumber(cat_handle, prog_handle,prop_num,&temp_value);
	*pVal = (uint8_t)temp_value;
	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropI8(
									 _in_  XCATHANDLE     cat_handle,
									 _in_  XPROGHANDLE prog_handle,
									 _in_  XCATALOG_PROP prop_num,
									 _out_ int8_t         *pVal /* \XRPC OUT */ )
{
	/*TBD- rewrite this function:
		- Check property size is UCHAR.
		- Navigate all XUCHAR properties from XCATALOG_GetPropNumber to this function */
	XULONG temp_value =0;
	XSTATUS status;

	status = XCATALOG_GetPropNumber(cat_handle, prog_handle,prop_num,&temp_value);
	*pVal = (int8_t)temp_value;
	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropShort(
									  _in_  XCATHANDLE     cat_handle,
									  _in_  XPROGHANDLE prog_handle,
									  _in_  XCATALOG_PROP prop_num,
									  _out_ XUSHORT         *pVal /* \XRPC OUT */ )
{

	/*TBD- rewrite this function:
	- Check property size is USHORT.
	- Navigate all XUSHORT properties from XCATALOG_GetPropNumber to this function */
	XULONG temp_value =0;
	XSTATUS status;

	status = XCATALOG_GetPropNumber(cat_handle, prog_handle,prop_num,&temp_value);
	*pVal = (XUSHORT)temp_value;

	return status;

}
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetProp32(
									  _in_  XCATHANDLE     cat_handle,
									  _in_  XPROGHANDLE prog_handle,
									  _in_  XCATALOG_PROP prop_num,
									  _out_ uint32_t     *pVal /* \XRPC OUT */ )
{

	/*TBD- rewrite this function:
	- Check property size is USHORT.
	- Navigate all XUSHORT properties from XCATALOG_GetPropNumber to this function */
	XULONG temp_value =0;
	XSTATUS status;

	status = XCATALOG_GetPropNumber(cat_handle, prog_handle,prop_num,&temp_value);
	*pVal = (uint32_t)temp_value;

	return status;

}
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropLong(
									 _in_  XCATHANDLE		cat_handle,
									 _in_  XPROGHANDLE		prog_handle,
									 _in_  XCATALOG_PROP	prop_num,
									 _out_ XULONG			*pVal /* \XRPC OUT */ )
{

	/*TBD- rewrite this function:
	- Check property size is XULONG.
	- Navigate all XULONG properties from XCATALOG_GetPropNumber to this function */

	return XCATALOG_GetPropNumber(cat_handle, prog_handle,prop_num,pVal);

}
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropXI64 (
									  _in_ XCATHANDLE cat_handle,
									  _in_ XPROGHANDLE prog_handle,
									  _in_ XCATALOG_PROP prop_num,
									  _out_ XI64 *pVal		/* \XRPC OUT */)
{
	//TBD- use a generic function to deal with all properties, in order to avoid duplication of code.
	XDEBUG_DEFINE_FUNC(XCATALOG_GetPropXI64)

	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	MACRO_ROUTER_GET(XI64,pVal)
#endif

	/* Can not get XI64 properties that are not implemented */
	if( (stat == X_OK) && (CATALOG_IsNotImplemented(prop_num) == XTRUE) ){
		stat = XCATALOG_ERR_INVALID_PARAMS;
		CATALOG_DEBUG_PRINT_CATALOG_INFO(cat_handle,XTRUE);
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
			"Can't get XI64 property that is not implemented, number = %d",prop_num);
		XDEBUG_ASSERT_ZERO("can't get XI64 property that is not implemented");
	}

	/* Currently there is no XI64 virtual properties */
	if( (stat == X_OK) && (CATALOG_IsVirtual(prop_num) == XTRUE) ){
		stat = XCATALOG_ERR_INVALID_PARAMS;
		CATALOG_DEBUG_PRINT_CATALOG_INFO(cat_handle,XTRUE);
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
			"Can't get a XI64 virtual property, number = %d",prop_num);
		XDEBUG_ASSERT_ZERO("Can't get a XI64 virtual property");
	}

	/*lock catalog*/

	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}

	/* Read directly from DB */
	if (stat == X_OK) {
		stat = XINFO_Read_Prop_XI64(cat_handle, prog_handle, prop_num, pVal);
	}

	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_IsPropInitialized(XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle,
										   XCATALOG_PROP prop_num,
										   XBOOL *val)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_IsPropInitialized)

	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/


	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    {
    XUSHORT db_id;

	db_id = prog_handle>>12;

	if((db_id)&&(prog_handle!=XPROGHANDLE_ILLEGAL)){
		if(CATALOG_IsTranscodeProp(prop_num)){
			stat = catalog_table[db_id].IsPropInitialized_func(cat_handle,prog_handle,prop_num,val);
		return stat;
		}
		else{
			XPROGHANDLE 	src_handle = XPROGHANDLE_ILLEGAL;
			stat = TRANSCODE_GetPropShort(cat_handle,prog_handle,E_XCATALOG_PROP_SOURCE_PROG_HANDLE,&src_handle);
			prog_handle = src_handle;
			}
		}
    }
#endif


	/*lock catalog*/
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}

	switch (prop_num) {
	case E_XCATALOG_PROP_DELETION_TIME_ENDED:
	case E_XCATALOG_PROP_CA_SERV_DATA_LENGTH:
	case E_XCATALOG_PROP_CA_SERV_DATA:
		if (stat == X_OK) {
			stat = PSCCA_IsCaPropInitialized (cat_handle,
				prog_handle, prop_num, val);
		}
		break;

	case E_XCATALOG_PROP_STRATEGY_FOREGROUND:
		if (stat == X_OK) {
			stat = XINFO_Is_Initialized (cat_handle, prog_handle,
				E_XCATALOG_PROP_FG_DEST_ID, val);
		}
		break;

	case E_XCATALOG_PROP_HISTORY_STATE:
		*val = XTRUE;
		break;
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL_GP
	case E_XCATALOG_PROP_RENTAL_GRACE_PERIOD:
		if (stat == X_OK) {
			stat = XINFO_Is_Initialized (cat_handle, prog_handle,
				E_XCATALOG_PROP_RENTAL_PERIOD, val);
		}
		XDEBUG_HIGH_REPORT_1(0u,"RF@NDS: E_XCATALOG_PROP_RENTAL_PERIOD init: %d\n", val);
		break;
#endif

	default:
		if (stat == X_OK) {
			//TBD- add function to calculate results
			/* Properties that are not implemented can not be initlized */
			if(CATALOG_IsNotImplemented(prop_num) == XTRUE){
				*val = XFALSE;
            }
			else if(CATALOG_IsVirtual(prop_num)== XTRUE){
				*val = XTRUE;
				XDEBUG_HIGH_REPORT_1(0u,"Virtual property %d. No initialization data available",prop_num);
			}
			else{
				stat = XINFO_Is_Initialized (cat_handle, prog_handle,
					prop_num, val);
			}
		}
		break;
	}


	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetProgramSizeInPercentage(XCATHANDLE cat_handle,
													XPROGHANDLE prog_handle,
													XUCHAR *size)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetProgramSizeInPercentage)

	/* TODO: lock; loop on all the view; add all the events */
	XQUOTA_ID quota_id;
	XULONG	  quota_size = 0;
	XULONG    prog_size = 0;
	XSTATUS   status = X_OK;

	/* Check in parameters */
	status = PSC_GetFatalError();
	XERR_GO(status == XSTATUS_OK);
	XERR_AB(size != NULL);
	status = E_CATALOG_NULL_POINTER;
	XERR_GO(cat_handle != XCATHANDLE_ILLEGAL);

	*size = 0;	/* init size to 0 */
	status = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DISK_QUOTA_ID, &quota_id);	XERR_GO(status == XSTATUS_OK);
	status = XQUOTA_GetMaxSizeInKB(quota_id, &quota_size);												XERR_GO(status == XSTATUS_OK);
	status = XCATALOG_GetProgramSize(cat_handle, prog_handle, &prog_size);								XERR_GO(status == XSTATUS_OK);

	/* Calculate the percentage of disk space*/
	XERR_GO(quota_size > 100);
	/* instead of doing: size*100/quota_size; we do: size / (quota_size/100) */
	quota_size = quota_size / 100;
	*size = (XUCHAR)((prog_size + quota_size - 1) / quota_size);	/* quota_size-1 is done to do truncate up */

	XDEBUG_EXIT_POINT;
	return (CATALOG_DEBUG_RETURN(status));
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetProgramSize (XCATHANDLE cat_handle,
										 XPROGHANDLE prog_handle,
										 XULONG *size)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetProgramSize)

	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
	XBOOL	isCimp = XFALSE;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	/*if fatal error occur, don't get into any public function*/
	*size = 0;

	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}

	/** For download event (CIMP), the logic of get program size is different then for DSAT,
		so get it from special function **/
	if (stat == X_OK) {
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_DOWNLOAD_EVENT,&isCimp);
	}

	if (stat == X_OK){
		if(isCimp == XFALSE){
			stat = CATALOG_GetDSATProgramSize(cat_handle,prog_handle,size);
	}
		else {/* DSAT events */
			stat = CATALOG_GetCIMPProgramSize(cat_handle,prog_handle,size);
		}
		}
		/*unlock catalog*/
		if (cat_lock_stat == X_OK)
			cat_lock_stat = XCATALOG_Unlock (cat_handle);
		if ((cat_lock_stat != X_OK) && (stat == X_OK))
			stat = cat_lock_stat;

		return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetRealDuration(XCATHANDLE cat_handle _in_,
										 XPROGHANDLE prog_handle _in_,
										 XDURATION *real_duration _out_)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetRealDuration)

	XSTATUS stat = X_OK;
	XBOOL	getActualFileSize = XFALSE;
	XBOOL	isCimp = XFALSE;
	XULONG	downloadStat = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
	XBOOL is_transcode = XFALSE;

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	XUSHORT trascodestat = E_XTRANSCODE_BOOKING_STATUS_ILLEGAL;
	XUSHORT db_id;
#endif
	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

 #ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	db_id = prog_handle >> 12;

	if((stat == X_OK)&&(db_id >0))
	{
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_TRANSCODE,&is_transcode);

		if((stat == X_OK)&&(is_transcode == XTRUE)){
			stat = XCATALOG_GetPropShort(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,&trascodestat);
		}

		if   ((stat == X_OK) && (is_transcode == XTRUE) &&
				((trascodestat == E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE)
				 ||(trascodestat == E_XTRANSCODE_BOOKING_STATUS_TRANSCODING)
				 ||(trascodestat == E_XTRANSCODE_BOOKING_STATUS_ENDING_TRANSCODE)
				 ||(trascodestat == E_XTRANSCODE_BOOKING_STATUS_SUSPENDED) ))
		{
			getActualFileSize = XTRUE;
		}

        is_transcode = XTRUE;
	}

#endif

    if (is_transcode == XFALSE )
	{
	/* if it's a download event (CIMP), check it's download status */
		if ((stat == X_OK)&&(is_transcode == XFALSE)) {
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_DOWNLOAD_EVENT,&isCimp);


	if ((stat == X_OK) && (isCimp == XTRUE)) {
		stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,&downloadStat);
	}

	/* if event is in the middle of downloading check for actual file size
	because real duration field is not accurate */
	if ((stat == X_OK) && (isCimp == XTRUE) &&
		((downloadStat == E_XDOWNLOAD_BOOKING_STATUS_STARTING_DOWNLOAD)
		 ||(downloadStat == E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING)
		 ||(downloadStat == E_XDOWNLOAD_BOOKING_STATUS_ENDING_DOWNLOAD)
		 ||(downloadStat == E_XDOWNLOAD_BOOKING_STATUS_SUSPENDED) ))
	{
		getActualFileSize = XTRUE;
	}
		}

	/* if event is recording or a review buffer event check for actual file size
	because real duration field is not accurate */
	if ((stat == X_OK) && (isCimp == XFALSE) &&
		(EVENT_InRecordingState(cat_handle, prog_handle) ||
				 CATALOG_IsReviewBuffer(cat_handle,prog_handle))&&(is_transcode == XFALSE))
	{
			getActualFileSize = XTRUE;
	}


	}

	/* Get the duration from the selected source*/
	if(getActualFileSize == XTRUE){
			stat = PVR_GetFileDuration (cat_handle, prog_handle, real_duration);
	}
    else
    {
			stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle, E_XCATALOG_PROP_DURATION_REAL, (XULONG *)real_duration);
		}

	return CATALOG_DEBUG_RETURN (stat);
}





/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetGuardTimeState (
	_in_ XCATHANDLE cat_handle,
	_in_ XPROGHANDLE prog_handle,
	_out_ XCATALOG_GUARD_TIME *pProgram_guard_time)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetGuardTimeState)

	XPROGRAM_ID prog_id;
	XSTATUS stat = X_OK;
	RECORD_HANDLE rec_handle = RECORD_HANDLE_ILLEGAL;  /* handle to the record object of the program */
	RECORD_STATE rec_state = E_RECORD_STATE_UNDEF; /* program recording state */

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	*pProgram_guard_time = E_XCATALOG_GUARD_TIME_UNDEF;

	/* search for program in the record module */
	if (stat == X_OK) {
		stat = XCATALOG_GetProgramId(cat_handle, prog_handle, &prog_id);
	}
	if (stat == X_OK) {
		stat = Record_FindByProgram (prog_id, &rec_handle);
	}
	/* set return value according to state */
	if (stat == X_OK) {
		stat = Record_GetState (rec_handle, &rec_state);
	}
	if (stat == X_OK) {
		switch (rec_state) {
			case E_RECORD_STATE_PRE_TUNE:
			case E_RECORD_STATE_SGT:
				*pProgram_guard_time = E_XCATALOG_GUARD_TIME_START;
				break;
#ifdef RECORD_EXTENSIONS
			case E_RECORD_STATE_SREX:
			case E_RECORD_STATE_EREX:
#endif
			case E_RECORD_STATE_BODY:
				*pProgram_guard_time = E_XCATALOG_GUARD_TIME_MIDDLE;
				break;
			case E_RECORD_STATE_EGT:
				*pProgram_guard_time = E_XCATALOG_GUARD_TIME_END;
				break;
			case E_RECORD_STATE_STOPPING:
			case E_RECORD_STATE_STOPPED:
				/* if program is in stop process then GT status is undefined */
				*pProgram_guard_time = E_XCATALOG_GUARD_TIME_UNDEF;
				break;
			default:
				break;
		} /* switch */
	}

	/* if program not recording then GT status is undefined */
	if (stat == RECORD_ERR_NOT_FOUND) {
		*pProgram_guard_time = E_XCATALOG_GUARD_TIME_UNDEF;
		stat = X_OK;
	}
	return CATALOG_DEBUG_RETURN (stat);
}

#if 0
/*===========================================================================*/
/* SARA_: Need to review those two functions */
PUBFUNC XSTATUS CATALOG_GetProperties(XCATHANDLE cat_handle,
											  XPROGHANDLE prog_handle,
											  XCATALOG_PROP *properties_num,
											  XULONG num_properties,
											  XULONG buffer_size,
											  XUSHORT *properties_index,
											  XUCHAR *properties_buffer)
{ /* buffer of received properties */
    XDEBUG_DEFINE_FUNC(CATALOG_GetPropertiesInternal)

    XSTATUS stat = X_OK;
    XUSHORT offset, prop_size;
    XCATALOG_PROP prop;
    XULONG i, num;
    XDB_PROP_FLAGS prop_flags = (XDB_PROP_FLAGS)0;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	if (properties_num) {
        num = num_properties;
    }
    else {
        if (num_properties == CATALOG_ALL_CACHED_DATA) {
            num = XINFO_PROP_LAST_CACHED; /*all cached properties */
        }
    }
    offset = 0;
    for (i = 0;i < num;i++) {
        if (properties_num) {
            prop = properties_num[i];
        }
        else {
            if (num_properties == CATALOG_ALL_CACHED_DATA) {
                prop = i; /* default: go for all cached data */
            }
        }
        prop_size = 0;

        stat = XINFO_Get_Prop_Len(cat_handle, prop, &prop_size, &prop_flags);

        if ((offset + prop_size) > buffer_size) {
            stat = X_ERROR;
        }
        if (stat != X_OK) {
            break;
        }
        properties_index[i] = offset;
        /***
        if ((prop_type==DB_PT_STRING) || (prop_type==DB_PT_STRING_EXT)) {
        ***/
        stat = XCATALOG_GetPropString(cat_handle,
			prog_handle, prop, properties_buffer + offset);
        /***
        } else {
            stat=XCATALOG_GetPropNumber (cat_handle,
				prog_handle,prop,properties_buffer+offset);
        }
        ***/
        offset = offset + prop_size;
        if (stat != X_OK) {
            break;
        }
    }

    properties_index[num] = offset; /* fill the last prop index */

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetProperties(XCATHANDLE cat_handle,
											  XPROGHANDLE prog_handle,
											  XCATALOG_PROP *properties_num,
											  XULONG num_properties,
											  XULONG buffer_size,
											  XUSHORT *properties_index,
											  XUCHAR *properties_buffer)
{ /* buffer of values to set for the properties */
    XDEBUG_DEFINE_FUNC(CATALOG_SetPropertiesInternal)

    XSTATUS stat = X_OK;
    XUSHORT offset, prop_size;
    XCATALOG_PROP prop;
    XULONG i, num;
    XDB_PROP_FLAGS prop_flags = (XDB_PROP_FLAGS)0;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	if (properties_num) {
        num = num_properties;
    }
    else {
        if (num_properties == CATALOG_ALL_CACHED_DATA) {
            num = XINFO_PROP_LAST_CACHED; /*all cached properties */
        }
    }
    offset = 0;
    for (i = 0;i < num;i++) {
        if (properties_num) {
            prop = properties_num[i];
        }
        else {
            if (num_properties == CATALOG_ALL_CACHED_DATA) {
                prop = i; /* default: go for all cached data */
            }
        }
        offset = properties_index[i];
        prop_size = 0;

        stat = XINFO_Get_Prop_Len(cat_handle, prop, &prop_size, &prop_flags);
        if (stat != X_OK) {
            break;
        }
        /*SARA: I think this code needs
		to be reviewed with the new DB structure */
        if (prop_flags & XDB_PROP_STRING) {
            stat = CATALOG_SetPropStringInternal(cat_handle,
				prog_handle, prop, properties_buffer + offset, XTRUE);
        }
        else {
            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, prop, *(properties_buffer + offset), XTRUE);
        }
        offset = offset + prop_size;
        if (stat != X_OK) {
            break;
        }
    }
    return stat;
}
#endif /*0*/
/*===========================================================================================
PRIVATE FUNCTIONS
===========================================================================================*/
/*===========================================================================*/
PRVFUNC XSTATUS CATALOG_GetDSATProgramSize (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XULONG *size)
{
	XSTATUS stat = X_OK;
	XBOOL isRB = XFALSE;
	/** Get size for DSAT events **/
	if (stat == X_OK) {
		stat = CATALOG_IsReviewBufferItem(cat_handle, prog_handle, &isRB);
	}

	/* If event is a RB event, handle it accordingly. */
	if (stat == X_OK && isRB == XTRUE) {
		stat = RB_GetEventApproxFileSize(cat_handle, prog_handle, size);
	}
	/* Otherwise, if event is recording, get its approximate size. */
	else if (stat == X_OK &&
		(EVENT_InToRecordState (cat_handle, prog_handle) == XTRUE ||
		EVENT_InRecordingState (cat_handle, prog_handle) == XTRUE)) {
			stat = CATALOG_GetProgramApproxSize (cat_handle, prog_handle, size);
	}
	/* Otherwise, if event is recorded, get its real size. */
	else if (stat == X_OK &&
		EVENT_InRecordedState (cat_handle, prog_handle) == XTRUE) {
			stat = CATALOG_GetProgramRealSize (cat_handle, prog_handle, size);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_setRequiredUpdates(XCATALOG_PROP prop_num,
										   XULONG val,
										   XUCHAR *updates)
/*!<
  \Description: Auxiliary function for setProp, sets the required flags
				in the updates bit mask.
  \Parameters:
		In:
			prop_num:		Property being changed.
			val:			New property value.
		Out:
			updates:		Updates bitmask.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_setRequiredUpdates)

    XSTATUS stat = X_OK;

    switch ( prop_num) {
    case E_XCATALOG_PROP_PPVMAN_ID:
        if (val != PPVMAN_ILLEGAL_ID) {
            UPDATE_SET_PPV (*updates);
        }
        break;
    default:
        break;
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_handlePropertyUpdate(XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XCATALOG_PROP prop_num,
											 XULONG val,
											 XULONG old_val,
											 XBOOL is_temp)
/*!<
  \Description: Auxiliary function for setProp, do the required updates
				after property has changed.
  \Parameters:
		In:
			cat_handle:		catalog handle.
			prog_handle:	program handle.
			prop_num:		Property being changed.
			val:			New property value.
			old_val:		Old property value.
			is_temp:		Whether program is temp.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_handlePropertyUpdate)

    XSTATUS stat = X_OK;
    XTIME new_time = XTIME_NULL, local_time = XTIME_NULL;
	XBOOL is_change = XFALSE;
	RECORD_HANDLE rec_handle = RECORD_HANDLE_ILLEGAL;
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
	XBOOL	isHDcapable = XFALSE;
	XBOOL is_ipvod = XFALSE;
	XCATHANDLE	cat_internal_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE header_prog_handle = XPROGRAM_ID_ILLEGAL;
	XBOOL		is_group_header = XFALSE;

	XULONG	booking_stat = E_XEVENT_STAT_ILLEGAL;
	XBOOL	is_failed;
	XULONG	content_stat;
	XULONG  record_booking_stat;
	XULONG  remind_booking_stat;
	XBOOL is_deleted = XFALSE;
	XBOOL is_local_palyback = XFALSE;
	XUSHORT play_session = 0;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	XUSHORT	transfer_session_count = 0;
	XUSHORT transcode_session_count =0;
#endif

#ifdef XTVSER_FEATURE_EMD_SUPPORT
    XBOOL is_record = XFALSE;
    XBOOL is_remind = XFALSE;

#endif
	XBOOL is_to_del = XFALSE;


    switch (prop_num) {
    case E_XCATALOG_PROP_START_TIME:
		/* set the local start time value. If time is 0 then set the local time to 0 as well because this is a null value*/
		new_time.time = val;
		if ((stat == X_OK) && (new_time.time != 0)) {
			stat = TDATE_ConvertToLocal (new_time, &local_time);
		}
		if (stat == X_OK) {
            stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
				E_XCATALOG_PROP_LOCAL_START_TIME, local_time.time, XTRUE);
		}

#ifdef RECORD_EXTENSIONS
	/* No break here because this code is relevant for start time changes as well */
	case E_XCATALOG_PROP_START_TIME_EXTENSION:
		if(stat == X_OK)
		{
            stat = CATALOG_UpdateStartTimeInternal(cat_handle, prog_handle, is_temp);
		}
        /*  No break here because the rest of the code is common */
	case E_XCATALOG_PROP_DURATION:
	case E_XCATALOG_PROP_END_TIME_EXTENSION:
		if (stat == X_OK)
		{
			if(prop_num != E_XCATALOG_PROP_START_TIME)
			{
                stat = CATALOG_UpdateDurationInternal(cat_handle, prog_handle, is_temp);
			}
		}
		break;
	case E_XCATALOG_PROP_START_TIME_EXTENDED:
#endif
        /* Notify change to pvr module if this program is currently recording */
        if (stat == X_OK) {
            stat = CATALOG_UpdatePvrProperties(cat_handle, 	prog_handle);
        }
        break;
    case E_XCATALOG_PROP_PRIORITY:

        if ((stat == X_OK) && (is_temp == XFALSE)) {
			/* As long as CATALOG_IsChangesLoop() does not change the value of
				is_change (which was initialized to XFALSE), I want to call SCHEDULER_Update(),
				so I am not checking the return value */
			CATALOG_IsChangesLoop(&is_change);
			if (is_change == XFALSE) {
				stat = SCHEDULER_Update();
    			if (stat == E_PSC_TIME_NOT_AVAILABLE) {
        			XDEBUG_ERROR_0(0u,":time wasn't available yet,scheduler not updated");
        			stat = X_OK;
    			}
			}
        }
        break;
    case E_XCATALOG_PROP_LOGICAL_CHANNEL:
        /* Do commit here to ensure sort works correctly even for temp items.*/
        if ((is_temp == XTRUE) && (val != 0)) {

            stat = CATALOG_CommitItem (cat_handle,
				prog_handle, E_COMMIT_CHANGE_SORT);

            XDEBUG_HIGH_REPORT_0(0u,"============AFTER LOGICAL CHANNEL WAS SET============\n");
            CATALOG_DEBUG_DISPLAY_PROG (cat_handle, prog_handle);
        }
        break;
	case E_XCATALOG_PROP_STRATEGY_RECORD:

/* Do strategy change only if there is a difference in the  values */
#ifdef XTVSER_FEATURE_EMD_SUPPORT
	if(stat == X_OK)
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_RECORD, &is_record);

    if (stat == X_OK && old_val != is_record)
    {
		stat = CATALOG_OnStrategyRecordSet(cat_handle, prog_handle);
    }

#else

		stat = CATALOG_OnStrategyRecordSet(cat_handle, prog_handle);
#endif
		break;
	case E_XCATALOG_PROP_STRATEGY_REMIND:
/* Do strategy change only if there is a difference in the  values */
#ifdef XTVSER_FEATURE_EMD_SUPPORT
	if(stat == X_OK)
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_REMIND, &is_remind);

    if (stat == X_OK && old_val != is_remind)
    {
		stat = CATALOG_OnStrategyRemindSet(cat_handle, prog_handle);
    }


#else
		stat = CATALOG_OnStrategyRemindSet(cat_handle, prog_handle);
#endif
		break;
	case E_XCATALOG_PROP_STRATEGY_RESUME:
		stat = CATALOG_OnStrategyResumeSet(cat_handle, prog_handle);
		break;
    case E_XCATALOG_PROP_EXPIRATION_TIME:
	case E_XCATALOG_PROP_PECM_STATE:
        if (is_temp == XFALSE) {
            /* Update expiration counter */
            stat = EXPIRY_Update();
            if (stat == E_PSC_TIME_NOT_AVAILABLE) {
                stat = X_OK;
            }
        }
        break;
    case E_XCATALOG_PROP_RECORD_TIME:
         new_time.time = val;
		/* set the local record time value. If time is 0 then set the local time to 0 as well because this is a null value*/
		if ((stat == X_OK) && (new_time.time != 0)) {
			stat = TDATE_ConvertToLocal (new_time, &local_time);
		}
		if (stat == X_OK) {
            stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_LOCAL_RECORD_TIME,
					local_time.time, XTRUE);
		}
        break;


	case E_XCATALOG_PROP_PPVMAN_ID:

		if ((stat == X_OK)&&(val!=PPVMAN_ILLEGAL_ID))
		{
			stat = XCATALOG_CalculateExpirationDate(cat_handle, prog_handle);
		}
		break;
	case E_XCATALOG_PROP_FED:
	case E_XCATALOG_PROP_MED:


	case E_XCATALOG_PROP_MULTI_PART:		  /* maybe we need to do whole
												analyze of the purchase packet again.
												NOT in this version. */
	case E_XCATALOG_PROP_IS_RE_PURCHASABLE:   /* maybe we need to do whole
												analyze of the purchase packet again.
												NOT in this version. */

	case E_XCATALOG_PROP_PVOD_EXPIRATION_TIME:
	case E_XCATALOG_PROP_EXPIRATION_POLICY:
	/*for purchase from disk in MOR*/
	case E_XCATALOG_PROP_GP_CORRECTION:
	case E_XCATALOG_PROP_CA_VIEWED:
	case E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY:
/* TBD - move this to plugin_pvod_control files - need to figure out how */

#ifdef XTVSER_FEATURE_PVOD_CONTROL
	case E_XCATALOG_PROP_HEADEND_PVOD_EXPIRATION_TIME:
#endif /* XTVSER_FEATURE_PVOD_CONTROL */

#ifdef FEATURE_OPPV_EXPIRATION_BY_RENTAL
    case E_XCATALOG_PROP_VIEWED:
#endif /*FEATURE_OPPV_EXPIRATION_BY_RENTAL*/

		if (stat == X_OK)
		{
			stat = XCATALOG_CalculateExpirationDate(cat_handle, prog_handle);
		}

		break;

	case E_XCATALOG_PROP_PURCHASE_PACKET_VALID:
#ifdef XTVSER_RECALC_EXPIRY
		if(stat == X_OK){
			stat = XCATALOG_SetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_RECALC_EXPIRATION_TIME,val);
		}
#endif
		if (stat == X_OK)
		{
			stat = XCATALOG_CalculateExpirationDate(cat_handle, prog_handle);
		}
		break;
	case E_XCATALOG_PROP_STREAM_DEFINITION_TYPE:
		if (stat == X_OK) {
			  if ((val == XSTREAM_DEFINITION_TYPE_VIDEO_HD) && (val != old_val)) { /* if stream definition is changed to HD*/
		    	  stat = CATALOG_IsPlatformHDcapable(&isHDcapable);
				  if ((stat == X_OK) && (isHDcapable == XFALSE)) { /* if platform is not HD capable*/
					  /*stream is HD and platform is incapable => if program is recording, needs to stop it */
					  /*check if program is recording */
					  stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);
					  if ((stat == X_OK) && (EVENT_InRecordingState (cat_handle, prog_handle))) {
						  stat = CATALOG_UpdateRecReason(cat_handle, prog_handle,
							  E_XREC_ERR_REASON_UNSUPPORTED_STREAM_TYPE, E_XREC_REASON_POLICY_DEFAULT, XTRUE);

						  if (stat == X_OK) {
							  stat = Record_FindByProgram (prog_id, &rec_handle);
						  }
						  if (stat == X_OK) {
							  stat = Record_Stop (rec_handle, XFALSE);
						  }
					  }
				  }
			  }
		  }

		  break;
	case E_XCATALOG_PROP_UPDATES_TEMPORARY:
	case E_XCATALOG_PROP_DISAPPEARED:
            stat = CATALOG_UpdatePvrProperties(cat_handle, 	prog_handle);
			/* if disappeared event is not recording - it is not error */
			if(stat == RECORD_ERR_NOT_FOUND)
			{
				stat = X_OK;
			}
		break;
	case E_XCATALOG_PROP_CANCELLED:
		/* Update XSEMS */
		/* IPVOD items are not monitored by XSEMS so ignore them */
		//TBD- put assert here for pullvod items case?
		if(stat == X_OK){
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
            E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &is_ipvod);
		}
		if((stat == X_OK) && (is_ipvod == XFALSE)){
			if(((XBOOL)old_val == XFALSE) && ((XBOOL)val == XTRUE))
		{
			stat = XSEMS_Delete(cat_handle, prog_handle);
		}
			else if(((XBOOL)old_val == XTRUE) && ((XBOOL)val == XFALSE))
		{
			stat = XSEMS_Add(cat_handle, prog_handle);
		}
		}
		break;

	/* if set E_XCATALOG_PROP_GROUP_PROGRAM_ID to a legal PROGRAM_ID,
	update E_XCATALOG_PROP_IS_GROUP_HEADER of the relvant program */
	case E_XCATALOG_PROP_GROUP_PROGRAM_ID:
		if(val != XPROGRAM_ID_ILLEGAL){
			if (stat==X_OK) {
				stat=CATALOG_GetInternalHandle (&cat_internal_handle);
			}
			/*find the header program*/
			if (stat==X_OK){
				stat=XCATALOG_FindById (cat_internal_handle,&header_prog_handle,val);
			}
			if((stat == X_OK) && (header_prog_handle != XPROGHANDLE_ILLEGAL)){
				/* set property only if value should be changed */
				stat = XCATALOG_GetPropBool(cat_internal_handle,header_prog_handle,
					E_XCATALOG_PROP_IS_GROUP_HEADER, &is_group_header);

				if((stat == X_OK) && (is_group_header == XFALSE)){
					stat = XCATALOG_SetPropBool(cat_internal_handle,header_prog_handle,
					E_XCATALOG_PROP_IS_GROUP_HEADER, XTRUE);
				}
			}
			else{ /* error ocurred */
				XDEBUG_ERROR_3( 0u,
				"Set E_XCATALOG_PROP_GROUP_PROGRAM_ID. Wrong param: val=%d, header_prog_handle=%d, stat=%d\n",
				val, header_prog_handle, stat);
			}
		}
		break;

	case E_XCATALOG_PROP_INTERNAL_RECORD_STATUS:
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_BOOKING_STATUS, &booking_stat);
		XERR_GO(stat == X_OK);
		CATALOG_GetNewScheduledEventStatus(booking_stat, val, &is_failed, &content_stat, &record_booking_stat, &remind_booking_stat);

		/* set calculated values to DB */
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, E_XCATALOG_PROP_IS_FAILED,is_failed,XFALSE);
		XERR_GO(stat == X_OK);
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, content_stat, XFALSE);
		XERR_GO(stat == X_OK);
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, record_booking_stat, XFALSE);
		XERR_GO(stat == X_OK);
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_REMINDER_BOOKING_STATUS, remind_booking_stat, XFALSE);
		XERR_GO(stat == X_OK);
		break;
#ifdef XTVSER_CONFIG_PROJECT_MOR
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	case E_XCATALOG_PROP_ACTIVE_TRANSCODE_SESSIONS_COUNT:
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle, E_XCATALOG_PROP_IS_LOCAL_PLAYBACK, &is_local_palyback);
		XERR_GO(stat == X_OK);
		stat = XCATALOG_GetPropShort(cat_handle ,prog_handle , E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT, &play_session);
		XERR_GO(stat == X_OK);
		stat = XCATALOG_GetPropShort(cat_handle ,prog_handle , E_XCATALOG_PROP_ACTIVE_TRANSFER_SESSION_COUNT, &transfer_session_count);
		XERR_GO(stat == X_OK);

		if((val == 0) && (is_local_palyback == XFALSE) && (play_session == 0)&&(transfer_session_count == 0))
		{
		stat = CATALOG_SetPropBooleanInternal(cat_handle , prog_handle ,E_XCATALOG_PROP_PLAYING, XFALSE , XTRUE);
		/* Delete the program if it already expired. */
		XERR_GO(stat == X_OK);
		XDEBUG_LOW_REPORT_1(0u,"is_palying set to false for Prog_handle %d",prog_handle);
		}
		else if(old_val==0 && val ==1)
		{
		stat = CATALOG_SetPropBooleanInternal(cat_handle , prog_handle ,E_XCATALOG_PROP_PLAYING, XTRUE , XTRUE);
		XERR_GO(stat == X_OK);
		XDEBUG_LOW_REPORT_1(0u," is_palying set to true for  Prog_handle %d ",prog_handle);
		}
		break;
	case E_XCATALOG_PROP_ACTIVE_TRANSFER_SESSION_COUNT:
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle, E_XCATALOG_PROP_IS_LOCAL_PLAYBACK, &is_local_palyback);
		XERR_GO(stat == X_OK);
		stat = XCATALOG_GetPropShort(cat_handle ,prog_handle , E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT, &play_session);
		XERR_GO(stat == X_OK);
		stat = XCATALOG_GetPropShort(cat_handle ,prog_handle , E_XCATALOG_PROP_ACTIVE_TRANSCODE_SESSIONS_COUNT, &transcode_session_count);
		XERR_GO(stat == X_OK);

		if((val == 0) && (is_local_palyback == XFALSE)&&(play_session == 0)&&(transcode_session_count == 0))
		{
		stat = CATALOG_SetPropBooleanInternal(cat_handle , prog_handle ,E_XCATALOG_PROP_PLAYING, XFALSE , XTRUE);
		/* Delete the program if it already expired. */
		XERR_GO(stat == X_OK);
		XDEBUG_LOW_REPORT_1(0u,"is_palying set to false for Prog_handle %d",prog_handle);
		}
		else if(old_val==0 && val ==1)
		{
		stat = CATALOG_SetPropBooleanInternal(cat_handle , prog_handle ,E_XCATALOG_PROP_PLAYING, XTRUE , XTRUE);
		XERR_GO(stat == X_OK);
		XDEBUG_LOW_REPORT_1(0u," is_palying set to true for  Prog_handle %d ",prog_handle);
		}
		break;
#endif
	case E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT:
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle, E_XCATALOG_PROP_IS_LOCAL_PLAYBACK, &is_local_palyback);
		XERR_GO(stat == X_OK);
		XDEBUG_LOW_REPORT_4(0u,"Play Session count  old value %d new value %d proghandle %d local playback %d",old_val,val,prog_handle,is_local_palyback);
		if((val == 0) && (is_local_palyback == XFALSE))
		{
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	stat = XCATALOG_GetPropShort(cat_handle ,prog_handle , E_XCATALOG_PROP_ACTIVE_TRANSFER_SESSION_COUNT, &transfer_session_count);
	XERR_GO(stat == X_OK);

	stat = XCATALOG_GetPropShort(cat_handle ,prog_handle , E_XCATALOG_PROP_ACTIVE_TRANSCODE_SESSIONS_COUNT, &transcode_session_count);
	XERR_GO(stat == X_OK);
	if((transfer_session_count == 0)&&(transcode_session_count == 0)){
#endif
		stat = CATALOG_SetPropBooleanInternal(cat_handle , prog_handle ,E_XCATALOG_PROP_PLAYING, XFALSE , XTRUE);
		/* Delete the program if it already expired. */
		XERR_GO(stat == X_OK);
		XDEBUG_LOW_REPORT_1(0u,"is_palying set to false for Prog_handle %d",prog_handle);
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
		}
#endif
		}
		else if(old_val==0 && val ==1)
		{
		stat = CATALOG_SetPropBooleanInternal(cat_handle , prog_handle ,E_XCATALOG_PROP_PLAYING, XTRUE , XTRUE);
		XERR_GO(stat == X_OK);
		XDEBUG_LOW_REPORT_1(0u," is_palying set to true for  Prog_handle %d ",prog_handle);
		}
		break;

	case E_XCATALOG_PROP_IS_LOCAL_PLAYBACK:
		stat = XCATALOG_GetPropShort(cat_handle ,prog_handle , E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT, &play_session);
		XERR_GO(stat == X_OK);
		XDEBUG_LOW_REPORT_3(0u,"Play Session count %d proghandle %d local playback %d",play_session,prog_handle,val);

		if((stat == X_OK) && (val == XTRUE))
		stat = CATALOG_SetPropBooleanInternal(cat_handle , prog_handle ,E_XCATALOG_PROP_PLAYING, XTRUE , XTRUE);
		else if((stat == X_OK) && (play_session == 0)){
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
				stat = XCATALOG_GetPropShort(cat_handle ,prog_handle , E_XCATALOG_PROP_ACTIVE_TRANSFER_SESSION_COUNT, &transfer_session_count);
				XERR_GO(stat == X_OK);

				stat = XCATALOG_GetPropShort(cat_handle ,prog_handle , E_XCATALOG_PROP_ACTIVE_TRANSCODE_SESSIONS_COUNT, &transcode_session_count);
				XERR_GO(stat == X_OK);
				if((transfer_session_count == 0)&&(transcode_session_count == 0)){
#endif

		stat = CATALOG_SetPropBooleanInternal(cat_handle , prog_handle ,E_XCATALOG_PROP_PLAYING, XFALSE , XTRUE);
		XERR_GO(stat == X_OK);
		XDEBUG_LOW_REPORT_1(0u,"is_palying set to false for Prog_handle %d",prog_handle);
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
		}
#endif
	}
		break;
#endif
	case E_XCATALOG_PROP_PLAYING:
		stat = XCATALOG_GetPropBool(cat_handle,
			prog_handle, E_XCATALOG_PROP_IS_DELETED, &is_to_del);
		XDEBUG_LOW_REPORT_3(0u," proghandle %d is_Playing %d is to delete %d",prog_handle,val,is_to_del);
		if(val == XFALSE)
		{
			stat = EXPIRY_DeleteExpired(cat_handle,prog_handle,&is_deleted);
			if((stat == X_OK) && (is_to_del == XTRUE)&& (is_deleted == XFALSE))
				{
					stat = XCATALOG_CommitDeleteItem(cat_handle,prog_handle);
					XDEBUG_LOW_REPORT_2(0u," Status of event which is deleted %d for proghandle %d",stat,prog_handle);
					if(stat == XSTATUS_ASYNCHRONOUS)
						stat = X_OK;
				}
		}
		break;


	default:
        break;
    }

	XDEBUG_EXIT_POINT;
    return stat;
}

#ifdef RECORD_EXTENSIONS

PRVFUNC XSTATUS CATALOG_CallUpdates(XCATHANDLE cat_handle,
									XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(CATALOG_CallUpdates)

    XSTATUS stat = X_OK;
    X_EXT_FLAGS ext_flags = 0;
    XBOOL	is_MANUAL_REC = XFALSE;
    XBOOL	is_ipvod = XFALSE;
	XBOOL is_change = XFALSE;

	if (stat == X_OK)
	{
		/* As long as CATALOG_IsChangesLoop() does not change the value of
				is_change (which was initialized to XFALSE), I want to call SCHEDULER_Update(),
				so I am not checking the return value */
		CATALOG_IsChangesLoop(&is_change);
		if (is_change == XFALSE) {
	    XDEBUG_HIGH_REPORT_0(0u,"update SCHEDULER\n");
        stat = SCHEDULER_Update();
	}
	}
	if (stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & ext_flags);
	}
	if (stat == X_OK)
	{
		is_MANUAL_REC = (XBOOL)EXT_FLAGS_IS_MANUAL_REC(ext_flags);
	}

	if(stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
            E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &is_ipvod);
    }

	if ((stat == X_OK) && (is_MANUAL_REC == XFALSE) && (is_ipvod == XFALSE))
	{
		XDEBUG_HIGH_REPORT_0(0u,"update SEMS\n");
        stat = XSEMS_Add (cat_handle, prog_handle);
	}
    if (stat == E_PSC_TIME_NOT_AVAILABLE) {
        XDEBUG_ERROR_0(0u,"Update before scheduler and XSEMS exist\n");
        stat = X_OK;
    }

	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_UpdateStartTimeInternal(XCATHANDLE cat_handle,
												XPROGHANDLE prog_handle,
												XBOOL is_temp)
/*!<
  \Description: Auxiliary function for synchronizing internal and external
				start times
				NOTE: Must be called from a locked area
  \Parameters:
		In:
			cat_handle:		catalog handle.
			prog_handle:	program handle.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_UpdateStartTimeInternal)

	XSTATUS stat = X_OK;
    XTIME time = XTIME_NULL, new_time = XTIME_NULL;
	XDURATION start_extension = XDURATION_NULL;
	XBOOL is_ext_init = XFALSE;

	if (stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber(cat_handle,
			prog_handle, E_XCATALOG_PROP_START_TIME, (XULONG*)&(time.time));
	}
	/* recording extension is not set at the first time the start time is set */
	if (stat == X_OK)
	{
        stat = XCATALOG_IsPropInitialized(cat_handle,
			prog_handle, E_XCATALOG_PROP_START_TIME_EXTENSION,&is_ext_init);
	}
	if (stat == X_OK)
	{
		if (is_ext_init == XTRUE) {
        	stat = XCATALOG_GetPropNumber(cat_handle,
				prog_handle, E_XCATALOG_PROP_START_TIME_EXTENSION,(XULONG*) &start_extension);
		} else {
			start_extension = 0;
		}
	}
	if (stat == X_OK)
	{
		new_time=TDATE_Add(time, (-1)*start_extension);
	}
	if (stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal(cat_handle,
			prog_handle, E_XCATALOG_PROP_START_TIME_EXTENDED, new_time.time, XTRUE);
	}

	if ((stat == X_OK) &&(!is_temp))
	{
        stat = CATALOG_CallUpdates(cat_handle, prog_handle);
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_UpdateDurationInternal(XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle,
											   XBOOL is_temp)
/*!<
  \Description: Auxiliary function for synchronizing internal and external
				durations
				NOTE: Must be called from a locked area
  \Parameters:
		In:
			cat_handle:		catalog handle.
			prog_handle:	program handle.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_UpdateDurationInternal)

	XSTATUS stat = X_OK;
    XDURATION old_duration = XDURATION_NULL;
    XDURATION new_duration = XDURATION_NULL;
	XDURATION start_extension = XDURATION_NULL;
	XDURATION end_extension = XDURATION_NULL;
	XBOOL is_ext_init = XFALSE;

	/* recording extension is not set at the first time the duration is set */
	if (stat == X_OK)
	{
        stat = XCATALOG_IsPropInitialized(cat_handle,
			prog_handle, E_XCATALOG_PROP_START_TIME_EXTENSION,&is_ext_init);
	}
	if (stat == X_OK)
	{
		if (is_ext_init == XTRUE) {
        	stat = XCATALOG_GetPropNumber(cat_handle,
				prog_handle, E_XCATALOG_PROP_START_TIME_EXTENSION,(XULONG*) &start_extension);
		} else {
			start_extension = 0;
		}
	}
	if (stat == X_OK)
	{
        stat = XCATALOG_IsPropInitialized(cat_handle,
			prog_handle, E_XCATALOG_PROP_END_TIME_EXTENSION,&is_ext_init);
	}
	if (stat == X_OK)
	{
		if (is_ext_init == XTRUE) {
        	stat = XCATALOG_GetPropNumber(cat_handle,
				prog_handle, E_XCATALOG_PROP_END_TIME_EXTENSION,(XULONG*) &end_extension);
		} else {
			end_extension = 0;
		}
	}
	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber(cat_handle,
			prog_handle, E_XCATALOG_PROP_DURATION, (XULONG*)&old_duration);
	}
	if(stat == X_OK)
	{
		new_duration=old_duration+start_extension+end_extension;
        stat = CATALOG_SetPropNumberInternal(cat_handle,
			prog_handle, E_XCATALOG_PROP_DURATION_EXTENDED, new_duration, XTRUE);
	}
	if ((stat == X_OK) &&(!is_temp))
	{
        stat = CATALOG_CallUpdates(cat_handle, prog_handle);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_SynchronizeTimesInternal(XCATHANDLE cat_handle)
/*!<
  \Description: Auxiliary function for synchronizing internal start time
				and duration with external and record extensions.
				Have to be called once at start of the system
				NOTE: Must be called from a locked area
  \Parameters:
		In:
			cat_handle:		catalog handle.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_SynchronizeTimesInternal)

	XSTATUS stat=X_OK;
	XSTATUS handle_stat=X_ERROR;
	XULONG size=0;
	XULONG i=0;
	XPROGHANDLE prog_handle;
    XBOOL is_temp = XFALSE;			/*is program temporary*/
    XUCHAR updates = UPDATE_DEFAULT;  /*updates need to be done to catalog*/

    if (stat == X_OK)
	{
        stat = XCATALOG_GetNumItems (cat_handle, &size);
	}

    for (i = 0;i < size;i++)
	{
        /*get program*/
        if (stat == X_OK)
		{
            handle_stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
            stat = handle_stat;
        }
		if (stat == X_OK) {
            stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, (XULONG *) & updates);
		}
		if (stat == X_OK) {
			is_temp = (XBOOL)UPDATE_IS_TEMP (updates);
		}

		if (stat == X_OK)
		{
            stat = CATALOG_UpdateStartTimeInternal(cat_handle, prog_handle, is_temp);
		}

		if (stat == X_OK)
		{
            stat = CATALOG_UpdateDurationInternal(cat_handle, prog_handle, is_temp);
		}

	    if (handle_stat == X_OK)
            handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;
	}

	return stat;
}

#endif /* RECORD_EXTENSIONS */

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_notifyBitsOfPropertyChanged(XCATHANDLE cat_handle,
													XPROGHANDLE prog_handle,
													XCATALOG_PROP prop_num,
													XULONG val,
													XULONG old_val)
/*!<
  \Description: Auxiliary function for setProp, notify that individual bits were set
				with in the whole num, has changed.
				can be used ONLY on prop that are in db itself (this calls xinfo functions)
  \Parameters:
		In:
			cat_handle:		catalog handle.
			prog_handle:	program handle.
			prop_num:		Property being changed.
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_notifyBitsOfPropertyChanged)

    XSTATUS stat = X_OK;
    XUSHORT prop_size_bits = BIT_PER_BYTE; /* I know that those prop are only CHAR so it is hard coded. */
    XUCHAR char_val = 0;
    XUCHAR char_old_val = 0;
	XCATALOG_PROP xcat_prop_bool_out;
	int i = 0;
#ifdef XTVSER_FEATURE_EMD_SUPPORT
       XBOOL changed_bit;
#endif
	//XCATALOG_GetPropertyInfo (cat_handle, prop_num, &prop_size, &prop_type);

	switch (prop_num){

		case E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY:
		case E_XCATALOG_PROP_UPDATES_TEMPORARY:
		case E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY:
		case E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY:

			/* because of the return values of DB a char in a long adress, we have to mem copy 1 char */
			/* i know that all of those properties are char so i copy 1 chart */

			char_val = (XUCHAR)val; /* this is the value give by the user (so we cast) */
			memcpy (&char_old_val,&old_val,1); /* this is the value retrived from DB (so we memcpy) */

			XDEBUG_HIGH_REPORT_5(0u,"change prog_handle=%d,bit_mask prop=%s=%d,old_val=0x%x,new_val=0x%x.",
				prog_handle, TYPE2STR_Xprop(prop_num), prop_num, char_old_val, char_val);

			for ( i = 0 ; i < prop_size_bits ; i++ ){
				xcat_prop_bool_out = XCATALOG_PROP_ILLEGAL;
				if ( X_IS_BIT_SET(char_val,i) != X_IS_BIT_SET(char_old_val,i) ){ /* if this bit is diffrent */
					 /* if an error happened at the iteration in the loop it is not a valid bit, maybe the next one is.
						that why we set now the stat to X_OK */
					stat = X_OK;
					stat = CATALOG_GetPropBoolFromBitMaskProp(prop_num, i, &xcat_prop_bool_out);
					if ( stat == X_OK && xcat_prop_bool_out != XCATALOG_PROP_ILLEGAL ){
						/* if this is a diffrent prop (= a bool in a bitmask so notify it changed) */
						XDEBUG_LOW_REPORT_3(0u, "bit=%d was changed, notifing also this prop=%s =%d.", i, TYPE2STR_Xprop(xcat_prop_bool_out),xcat_prop_bool_out );
						stat = CATALOG_notifyPropertyChanged(cat_handle, prog_handle, xcat_prop_bool_out,XTRUE);
#ifdef XTVSER_FEATURE_EMD_SUPPORT
						changed_bit =  X_IS_BIT_SET(char_val,i);
						CATALOG_PropertyUpdatePPVRDB( cat_handle,prog_handle,xcat_prop_bool_out , &changed_bit);
#endif
					}
				}
			} /* for */
			break;

		default:
			// realy do nothing
			break;
	}

    return X_OK; /* not beeing able to nofity abot bool prop is always OK */
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_GetPropBoolFromBitMaskProp ( _in_  XCATALOG_PROP xcat_bimask_prop_num,
													 _in_  XUCHAR bit,
													 _out_ XCATALOG_PROP *xcat_bool_prop_out)
/*!<
\Description:
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC(CATALOG_GetPropBoolFromBitMaskProp)

	*xcat_bool_prop_out = XCATALOG_PROP_ILLEGAL;

	XDEBUG_HIGH_REPORT_3(0u,"getting bool of: bitmask_prop =%s =%d, in bit=%d" ,
			TYPE2STR_Xprop(xcat_bimask_prop_num), xcat_bimask_prop_num, bit);

	switch (xcat_bimask_prop_num){
		case E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY:
			switch (bit){
				XCATALLOG_BIT_2_BOOL_PROP (F_E_EXT_COPY, E_XCATALOG_PROP_COPY);
				XCATALLOG_BIT_2_BOOL_PROP (F_E_EXT_COPIED, E_XCATALOG_PROP_COPIED);
				XCATALLOG_BIT_2_BOOL_PROP (F_E_EXT_VIEWED, E_XCATALOG_PROP_VIEWED);
				XCATALLOG_BIT_2_BOOL_PROP (F_E_EXT_KEEP, E_XCATALOG_PROP_KEEP);
				XCATALLOG_BIT_2_BOOL_PROP (F_E_EXT_TAPING_ALLOWED, E_XCATALOG_PROP_TAPING_ALLOWED);
				XCATALLOG_BIT_2_BOOL_PROP (F_E_EXT_CA_VIEWED, E_XCATALOG_PROP_CA_VIEWED);
				XCATALLOG_BIT_2_BOOL_PROP (F_E_EXT_SCHEDULE_CHANGED, E_XCATALOG_PROP_SCHEDULE_CHANGED);
				XCATALLOG_BIT_2_BOOL_PROP (F_E_EXT_PARENT_EVENT_VALID, E_XCATALOG_PROP_PARENT_EVENT_VALID);
				default:
					XDEBUG_ASSERT_ZERO("no such bit.");
					return X_ERROR;
			}
			break; //case E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY:

		case E_XCATALOG_PROP_UPDATES_TEMPORARY:
			switch (bit){
				XCATALLOG_BIT_2_BOOL_PROP (F_UPDATE_SCHED, XCATALOG_PROP_ILLEGAL);
				XCATALLOG_BIT_2_BOOL_PROP (F_UPDATE_SEMS, XCATALOG_PROP_ILLEGAL);
				XCATALLOG_BIT_2_BOOL_PROP (F_UPDATE_PPV, E_XCATALOG_PROP_IPPV);
				XCATALLOG_BIT_2_BOOL_PROP (F_UPDATE_DEL, E_XCATALOG_PROP_IS_DELETED);
				XCATALLOG_BIT_2_BOOL_PROP (F_UPDATE_NEW, E_XCATALOG_PROP_NEW);
				XCATALLOG_BIT_2_BOOL_PROP (F_UPDATE_DISAPP, E_XCATALOG_PROP_DISAPPEARED);
				XCATALLOG_BIT_2_BOOL_PROP (F_UPDATE_TEMP, E_XCATALOG_PROP_TEMP);
				XCATALLOG_BIT_2_BOOL_PROP (F_UPDATE_CANCEL, E_XCATALOG_PROP_CANCEL);
				default:
					XDEBUG_ASSERT_ZERO("no such bit.");
					return X_ERROR;
			}
			break; //case E_XCATALOG_PROP_UPDATES_TEMPORARY:
		case E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY:
			switch (bit){
				XCATALLOG_BIT_2_BOOL_PROP (F_E_EXT_OPPV, E_XCATALOG_PROP_OPPV);
				XCATALLOG_BIT_2_BOOL_PROP (F_E_EXT_MANUAL_REC, E_XCATALOG_PROP_MANUAL_RECORD);
				XCATALLOG_BIT_2_BOOL_PROP (F_E_EXT_REVIEW_BUFFER, E_XCATALOG_PROP_REVIEW_BUFFER);
				XCATALLOG_BIT_2_BOOL_PROP (F_E_EXT_DST, E_XCATALOG_PROP_DST);
				XCATALLOG_BIT_2_BOOL_PROP (F_E_EXT_TEMP_PLAYED_RB, E_XCATALOG_PROP_TEMP_PLAYED_RB);
				XCATALLOG_BIT_2_BOOL_PROP (F_E_EXT_INFO_AVAILABLE, E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE);
				XCATALLOG_BIT_2_BOOL_PROP (F_E_EXT_RESERVED_1, XCATALOG_PROP_ILLEGAL);
				XCATALLOG_BIT_2_BOOL_PROP (F_E_EXT_REC_RB_REQ, E_XCATALOG_PROP_SAVE_FROM_RB);
				default:
					XDEBUG_ASSERT_ZERO("no such bit.");
					return X_ERROR;
			}
			break; //case E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY:
		case E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY:
			switch (bit){
				XCATALLOG_BIT_2_BOOL_PROP (F_E_RESERVED_1, XCATALOG_PROP_ILLEGAL);
				XCATALLOG_BIT_2_BOOL_PROP (F_E_TEMP_SRB, E_XCATALOG_PROP_TEMP_SRB);
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
				XCATALLOG_BIT_2_BOOL_PROP (F_E_CA_ENTITLED, XCATALOG_PROP_ILLEGAL);
#endif
				XCATALLOG_BIT_2_BOOL_PROP (F_E_PURCHASE_PACKET_VALID, XCATALOG_PROP_ILLEGAL);
				XCATALLOG_BIT_2_BOOL_PROP (F_E_IS_CANCELLED, E_XCATALOG_PROP_CANCELLED);
				XCATALLOG_BIT_2_BOOL_PROP (F_E_IS_PARENTAL_LOCK, E_XCATALOG_PROP_PARENTAL_LOCK);
				XCATALLOG_BIT_2_BOOL_PROP (F_E_IS_RADIO_SERVICE, E_XCATALOG_PROP_RADIO_SERVICE);
				XCATALLOG_BIT_2_BOOL_PROP (F_E_MULTI_PART, XCATALOG_PROP_ILLEGAL);
				default:
					XDEBUG_ASSERT_ZERO("no such bit.");
					return X_ERROR;
			}
			break; //case E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY:
		default:
			XDEBUG_ASSERT_ZERO("not a supported bitmask prop.");
			return X_ERROR;
	} /* switch (xcat_bimask_prop_num)*/


	if ( *xcat_bool_prop_out == XCATALOG_PROP_ILLEGAL ){
		XDEBUG_ERROR_2(0u,"an illegeal bit=%d was set in the bitmask=%d.",bit,xcat_bimask_prop_num);
		return X_ERROR; /* if not a legal prop - return error */
	}

	XDEBUG_HIGH_REPORT_2(0u,"finished X_OK. *xcat_bool_prop_out =%s =%d." ,
				TYPE2STR_Xprop(*xcat_bool_prop_out), *xcat_bool_prop_out );

	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_OnStrategyRecordSet(XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle)
/*!<
  \Description: Handle setting record strategy on/off
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_OnStrategyRecordSet)

    XSTATUS stat = X_OK;

    XSTATUS	handle_stat = X_ERROR;
    XSTATUS	handle_stat2 = X_ERROR;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XULONG catalog_size;
    int i;
    XPROGHANDLE prog_handle_rb, prog_handle_remind;
    XPROGRAM_ID prog_id, prog_id_rb;
	XLOCATOR_EVENT		event_locator, event_locator_rb,event_locator_rem,event_locator_rec;
    XBOOL	rb_entry_found = XFALSE;
    XCATHANDLE psc_cat_handle;
	XBOOL is_same_loc = XFALSE; /* whether locators are the same */
	XBOOL is_record = XFALSE;
	XBOOL is_remind = XFALSE;
	XULONG	PlannerFlag;

	if(stat == X_OK)
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
			E_XCATALOG_PROP_STRATEGY_RECORD, &is_record);

	if(stat == X_OK)
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
			E_XCATALOG_PROP_STRATEGY_REMIND, &is_remind);

	XDEBUG_LOW_REPORT_3 (0u, "prog_handle %d is_remind %d is_record %d", prog_handle, is_remind, is_record );


    if ((stat == X_OK) && is_record && (EVENT_InNoRecordState (cat_handle, prog_handle)))
	{
		/* event might be RB - look if there is an RB entry for same event
		and combine them to record entry */

		XDEBUG_HIGH_REPORT_0(0u,"Set for record");

        if (stat == X_OK)
            stat = XCATALOG_GetProgramId (cat_handle, prog_handle, & prog_id);

        if (stat == X_OK)
            stat = CATALOG_GetEventRef (cat_handle, prog_handle, &event_locator);

        rb_entry_found = XFALSE;

        /*lock catalog*/
        if (stat == X_OK)
            cat_lock_stat = XCATALOG_Lock (cat_handle);

		if ((cat_lock_stat != X_OK) && (stat == X_OK))
            stat = cat_lock_stat;

        if (stat == X_OK)
            stat = CATALOG_GetInternalHandle (&psc_cat_handle);

		if (stat == X_OK)
            stat = XCATALOG_GetNumItems (psc_cat_handle, (XULONG *) & catalog_size);

        for (i = 0; i < catalog_size && stat == X_OK; i ++)	{
            if (stat == X_OK)
                stat = XCATALOG_GetItem (psc_cat_handle, & prog_handle_rb, i);

            if (stat == X_OK)
                stat = XCATALOG_GetProgramId (psc_cat_handle, prog_handle_rb, & prog_id_rb);

            if (prog_id_rb == prog_id) /* same DB entry */
				continue;

            if (prog_id_rb != prog_id) {/* not same DB entry */
				if (stat == X_OK)
					stat = CATALOG_GetEventRef (psc_cat_handle, prog_handle_rb,&event_locator_rb);

				if (stat == X_OK)
					stat = XMW_LOCATOR_EVENT_IsSame (&event_locator, &event_locator_rb, &is_same_loc);

				/* check if it is RB entry for the same event */
				if ((stat == X_OK) && (is_same_loc == XTRUE)) {
                    if (CATALOG_IsReviewBuffer (psc_cat_handle, prog_handle_rb)) {

						XDEBUG_LOW_REPORT_2 ( 0u, "A matching RB entry found handle:%d prog_id:%d", prog_handle_rb, prog_id_rb );

						/* When such a RB entry found, hide the reminder entry and make RB entry visible */
                        rb_entry_found = XTRUE;

						/* Exclude the reminder entry for conflict management since it is going to remain as hidden item */
						stat = XCATALOG_GetPropNumber(
										cat_handle,
										prog_handle,
										E_XCATALOG_PROP_PLANNER_FLAGS,
										&PlannerFlag);

						if(stat==X_OK)
						{
							PlannerFlag = (PlannerFlag & 0XFFFFFFEF);

							stat = XCATALOG_SetPropNumber (
												cat_handle,
												prog_handle,
												E_XCATALOG_PROP_PLANNER_FLAGS,
												PlannerFlag );

							XDEBUG_LOW_REPORT_1 ( 0u, "Excluded program %d from RCM conflict handling %d", prog_handle );
						}


                        /* Change the RB to SFRB entry */
                        if (stat == X_OK)
                            stat = RB_SetSaveItemFromRBInternal(psc_cat_handle, prog_handle_rb, XTRUE);

						if (stat == X_OK)
                            stat = CATALOG_SetPropNumberInternal(psc_cat_handle, prog_handle_rb,
								E_XCATALOG_PROP_SHOW_ITEM, (XULONG) XTRUE, XTRUE);

                        if (stat == X_OK) {
				            handle_stat2 = XCATALOG_FindById(psc_cat_handle, &prog_handle_remind, prog_id);
                            stat = handle_stat2;
                        }

                         /*free program handle*/
                        if (stat == X_OK)
						    handle_stat2 = XCATALOG_FreeProgramHandle (psc_cat_handle, prog_handle_remind);

						if ((handle_stat2 != X_OK) && (stat == X_OK))
                            stat = handle_stat2;

						/* if event is recorded set it to be resumed */
						if ((stat == X_OK) && (EVENT_InRecordedState (psc_cat_handle, prog_handle_rb) == XTRUE))

							stat = CATALOG_SetPropBooleanInternal (psc_cat_handle, prog_handle_rb,
															E_XCATALOG_PROP_STRATEGY_RESUME,XTRUE,XTRUE);

                         /*free program handle*/
                        if (stat == X_OK)
							handle_stat = XCATALOG_FreeProgramHandle (psc_cat_handle,prog_handle_rb);

                        if ((handle_stat != X_OK) && (stat == X_OK))
                            stat = handle_stat;

                        /* Reset and hide the reminder entry  */
                        if (stat == X_OK) {
				            XDEBUG_LOW_REPORT_1 (0u, "Changing the strategy back to to REMIND for prog %d", prog_handle );
							stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
								E_XCATALOG_PROP_SHOW_ITEM, (XULONG) XFALSE, XTRUE);

							/* Set the strategy back to reminder  */
							if ( stat==X_OK)
							{

#ifdef XTVSER_FEATURE_EMD_SUPPORT
								XBOOL old_bool;
								/*sabitha:Read the property before setting it*/
								stat = XINFO_Read_Prop_Bool(cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD,&old_bool);
#endif
								stat = XINFO_Write_Prop_Bool(
														cat_handle,
														prog_handle,
														E_XCATALOG_PROP_STRATEGY_RECORD,XFALSE);
								/*add the update to the ppvr db here*/
#ifdef XTVSER_FEATURE_EMD_SUPPORT
								XBOOL val = XFALSE;
								if ((stat == X_OK) && ( val != old_bool))
									CATALOG_PropertyUpdatePPVRDB( cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD, &val);
#endif
							}

							if ( stat==X_OK)

							{

#ifdef XTVSER_FEATURE_EMD_SUPPORT

								XBOOL old_bool;
								XBOOL val = XTRUE;
								/*sabitha:Read the property before setting it*/
								stat = XINFO_Read_Prop_Bool(cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND,&old_bool);
#endif

								stat = XINFO_Write_Prop_Bool(
														cat_handle,
														prog_handle,
														E_XCATALOG_PROP_STRATEGY_REMIND,XTRUE);
								/*add the update to the ppvr db here*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
								if ((stat == X_OK) && ( val != old_bool))
									CATALOG_PropertyUpdatePPVRDB( cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND, &val);
#endif


							}
                        }
                        break;
                    }
                }
            }

            /*free program handle*/
            if (stat == X_OK)
                handle_stat = XCATALOG_FreeProgramHandle (psc_cat_handle, prog_handle_rb);

			if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;

        } /* for */

		/*unlock catalog*/
		if (cat_lock_stat == X_OK)
			cat_lock_stat = XCATALOG_Unlock (cat_handle);

		if ((cat_lock_stat != X_OK) && (stat == X_OK))
			stat = cat_lock_stat;

		/* no RB exists - mark the reminder entry to be 'record' */
		if (rb_entry_found == XFALSE) {
			XDEBUG_HIGH_REPORT_2(0u,"RB - there is no RB item, regular Upgrade prog_id=%d , stat=%d\n", prog_id, stat);
			stat = CATALOG_setEventToRecord(cat_handle, prog_handle, XTRUE);
		}
    }


	if( (stat == X_OK) && (is_record==XFALSE))
	{
		/*
		 * If strategy is changed for a recording which is yet to start
		 * change the internal record status NONE as it is going to be reminder
		 * once strategy changed
		 */
		if(EVENT_IsRecord (cat_handle, prog_handle))
		{
			XDEBUG_LOW_REPORT_0(0u,"Changing the strategy of future event ");

			if(stat == X_OK)
				stat = CATALOG_setEventToRecord(cat_handle, prog_handle, XFALSE);

			if(stat == X_OK)
				stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
					E_XCATALOG_PROP_EVENT_STATUS, E_XEVENT_STAT_ILLEGAL, XTRUE);
		}
		else
		{
	/*
	 * when engine resets the record strategy,
	 * check if another entry exists already with the same locator.
	 * When such locator exists, as it is possible only on reminder & record, don't change the
	 * strategy. (Since it is a callback, revert back the changes)
	 * check if it is possible to move this code prior to property change
	 */

		/* Find Reminder entry and set its visibility to XTRUE */
		if (stat == X_OK)
		{
			stat = XCATALOG_GetNumItems (cat_handle, (XULONG *) & catalog_size);
		}
		if (stat == X_OK)
		{
			stat = CATALOG_GetEventRef (cat_handle, prog_handle,&event_locator_rec);
		}

		for( i=0 ; i<catalog_size ; i++ )
		{
			if (stat == X_OK)
				stat = XCATALOG_GetItem (cat_handle, &prog_handle_remind, i);

			if (stat == X_OK)
			{
				stat = CATALOG_GetEventRef (cat_handle, prog_handle_remind,&event_locator_rem);
			}

			if (stat == X_OK)
				stat = XMW_LOCATOR_EVENT_IsSame(&event_locator_rem, &event_locator_rec, &is_same_loc);

			if(is_same_loc \
				&& (prog_handle_remind!=prog_handle) \
				&&( stat==X_OK) )
			{
				XBOOL old_bool;
				XDEBUG_LOW_REPORT_2 (0u, "Change the record strategy of prog %d back to TRUE and remind proghandle %d", prog_handle,prog_handle_remind);
				/*sabitha:Read the property before setting it*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
				stat = XINFO_Read_Prop_Bool(cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD,&old_bool);
#endif
				stat = XINFO_Write_Prop_Bool(
										cat_handle,
										prog_handle,
										E_XCATALOG_PROP_STRATEGY_RECORD,
										XTRUE );
				/*add the update to the ppvr db here*/
#ifdef XTVSER_FEATURE_EMD_SUPPORT
				XBOOL val = XTRUE;
				if ((stat == X_OK) && ( val != old_bool))
					CATALOG_PropertyUpdatePPVRDB( cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD, &val);
#endif
			}
		}
	}
	}

	MIL_LOG_3(stat,	SET_EVENT_STRATEGY_RECORD__XPROGRAM_ID_d_STATUS_d_IS_RECORD_d,
						prog_id,stat, is_record);

	XDEBUG_HIGH_REPORT_3(0u,"Set event record strategy:pid:%d,status:%d,is_record:%d\n",
			prog_id,stat, is_record);

	XDEBUG_ASSERT(stat == X_OK);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_OnStrategyRemindSet(XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle)
/*!<
  \Description: Handle setting remind strategy on/off
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_OnStrategyRemindSet)

    XSTATUS stat = X_OK;
	XBOOL is_remind = XFALSE;
	XBOOL is_record = XFALSE;
#ifdef XTVSER_CONFIG_SYSTEM_TYPE_DUAL_DECODE
    XBOOL is_FG = XFALSE;
#endif /* XTVSER_CONFIG_SYSTEM_TYPE_DUAL_DECODE */
	XTIME current_time = XTIME_ZERO;
	XTIME start_time = XTIME_ZERO;
	XPROGHANDLE	prog_handle_rem = XPROGHANDLE_ILLEGAL;
	XBOOL	isRB=XFALSE;
	XBOOL 	isMatchFound=XFALSE;
	XBOOL	is_same_loc=XFALSE;
	XBOOL 	is_start_time_same = XFALSE;
	XTIME	rem_prog_sttime = XTIME_ZERO;
	XTIME	rec_prog_sttime = XTIME_ZERO;

	int i=0;
	XULONG catalog_size = 0;
	XLOCATOR_EVENT	event_locator_rec,event_locator_rem;
	XULONG	PlannerFlag;
    XBOOL 	IsTBR=XFALSE;

	if(stat == X_OK)
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
			E_XCATALOG_PROP_STRATEGY_RECORD, &is_record);

	if(stat == X_OK)
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
			E_XCATALOG_PROP_STRATEGY_REMIND, &is_remind);
#ifdef XTVSER_CONFIG_SYSTEM_TYPE_DUAL_DECODE
    if (stat == X_OK)
        XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_FOREGROUND, &is_FG);

    if (stat == X_OK && is_remind == XTRUE && is_FG == XTRUE) {
        XDEBUG_ASSERT_ZERO("FG recording cant be downgrade to a reminder");
		stat = XCATALOG_ERR_INVALID_PARAMS;
	}
#endif

    /*If we set strategy to remind, but event is not in any remind status yet. */
    if ((stat == X_OK)&&(is_remind) && (EVENT_InNoRemindState(cat_handle, prog_handle)))
	{
		XDEBUG_HIGH_REPORT_0(0u,"Set to remind");
		stat = TDATE_GetCurrent(&current_time);
		if(stat == X_OK){
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME ,&start_time.time);
		}

		/*If the event has not yet started, set the status as remind*/
		if(stat == X_OK){
			if((TDATE_Compare(start_time, current_time)==1)||(start_time.time==0)){
				stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG)E_XEVENT_STAT_REMIND, XFALSE);
				if(stat == X_OK) {
					stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_REMIND_STATUS,
							(XULONG)E_INTERNAL_REM_TO_REMIND, XTRUE);
				}
			}
			else
			{
				/* If event started already */

				/* If the recording program is SFRB change it to nonSFRB */
				if (stat == X_OK)
				{
					stat = CATALOG_IsReviewBufferItem(cat_handle, prog_handle, &isRB);
				}
				if(isRB)
				{
                    /* this item has an RB entry - mark the RB entry as recording */
                    if (stat == X_OK)
                    {
                    	XDEBUG_LOW_REPORT_1 (0u, "prog_handle:%d is made as nonSFRB", prog_handle );
                        stat = RB_SetSaveItemFromRBInternal(cat_handle, prog_handle, XFALSE);
					}
				}

				/* Find Reminder entry and set its visibility to XTRUE */
				if (stat == X_OK)
				{
            		stat = XCATALOG_GetNumItems (cat_handle, (XULONG *) & catalog_size);
				}
				if (stat == X_OK)
				{
					stat = CATALOG_GetEventRef (cat_handle, prog_handle,&event_locator_rec);
				}

				for( i=0 ; i<catalog_size ; i++ )
				{
					if (stat == X_OK)
						stat = XCATALOG_GetItem (cat_handle, &prog_handle_rem, i);

					if (stat == X_OK)
					{
						stat = CATALOG_GetEventRef (cat_handle, prog_handle_rem,&event_locator_rem);
					}

					if (stat == X_OK)
						stat = XMW_LOCATOR_EVENT_IsSame(&event_locator_rem, &event_locator_rec, &is_same_loc);

					if(is_same_loc&&(prog_handle_rem!=prog_handle))
					{
						/* Set the visiblity of reminder entry to XTRUE */
	                    stat = CATALOG_SetPropNumberInternal(
	                    							cat_handle,
	                    							prog_handle_rem,
													E_XCATALOG_PROP_SHOW_ITEM,
													(XULONG)XTRUE,
													XTRUE);

						/* Exclude this job from RCM's conflict handling */
						if(stat==X_OK)
						{
							stat = XCATALOG_GetPropNumber(
												cat_handle,
												prog_handle_rem,
												E_XCATALOG_PROP_PLANNER_FLAGS,
												&PlannerFlag);

    }

						if(stat==X_OK)
						{
							PlannerFlag = (PlannerFlag | 0X00000010);

							stat = XCATALOG_SetPropNumber (
												cat_handle,
												prog_handle_rem,
												E_XCATALOG_PROP_PLANNER_FLAGS,
												PlannerFlag );
    }

						isMatchFound = XTRUE;
						break;
					}
				}

				if(isMatchFound==XFALSE)
				{
					/* Set recording program invisible */
					if (stat == X_OK)
					{
						stat = CATALOG_SetPropNumberInternal(
											cat_handle,
											prog_handle,
											E_XCATALOG_PROP_SHOW_ITEM,
											(XULONG) XTRUE,
											XTRUE);
					}

				}
				else
				{
					/* Set recording program invisible */
					if (stat == X_OK)
					{
						stat = CATALOG_SetPropNumberInternal(
												cat_handle,
												prog_handle,
												E_XCATALOG_PROP_SHOW_ITEM,
												(XULONG) XFALSE,
												XTRUE);
					}

					/* Set recordinng strategy back */
					/* Set the strategy back to reminder  */
					if ( stat==X_OK)
					{
#ifdef XTVSER_FEATURE_EMD_SUPPORT
						XBOOL old_bool;
						/*sabitha:Read the property before setting it*/
						stat = XINFO_Read_Prop_Bool(cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD,&old_bool);
#endif
						stat = XINFO_Write_Prop_Bool( cat_handle,
												prog_handle,
												E_XCATALOG_PROP_STRATEGY_RECORD,XTRUE);
						/* add the update to the ppvr db here*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
						XBOOL val = XTRUE;
						if ((stat == X_OK) && ( val != old_bool ))
							CATALOG_PropertyUpdatePPVRDB( cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD, &val);
#endif
					}

					if ( stat==X_OK)
					{

#ifdef XTVSER_FEATURE_EMD_SUPPORT
						XBOOL old_bool;
						XBOOL val = XFALSE;
						/*sabitha:Read the property before setting it*/

						stat = XINFO_Read_Prop_Bool(cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND,&old_bool);
#endif
						stat = XINFO_Write_Prop_Bool(
												cat_handle,
												prog_handle,
												E_XCATALOG_PROP_STRATEGY_REMIND,XFALSE);
						/* add the update to the ppvr db here*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
						if ((stat == X_OK) && ( val != old_bool))
							CATALOG_PropertyUpdatePPVRDB( cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND, &val);
#endif
					}

				}
			}
		}
    }

	/* Upgrade to recording so remind to XFALSE record to XTRUE */
	if((stat==X_OK)&&(is_remind==XFALSE))
	{
		isMatchFound = XFALSE;


        stat = XCATALOG_GetPropBool(
                                cat_handle,
                                prog_handle,
                                E_XCATALOG_PROP_MANUAL_RECORD,
                                &IsTBR );

        if ((stat == X_OK)&&(IsTBR==XFALSE)){
		/* Find Reminder entry and set its visibility to XTRUE */

			stat = XCATALOG_GetNumItems (cat_handle, (XULONG *) & catalog_size);

		    if (stat == X_OK)
		    {
			    stat = CATALOG_GetEventRef (cat_handle, prog_handle,&event_locator_rec);
		    }

		    for( i=0 ; i<catalog_size ; i++ )
		    {
			    if (stat == X_OK)
				    stat = XCATALOG_GetItem (cat_handle, &prog_handle_rem, i);

			    if (stat == X_OK)
			    {
				    stat = CATALOG_GetEventRef (cat_handle, prog_handle_rem,&event_locator_rem);
			    }

			    if (stat == X_OK)
				    stat = XMW_LOCATOR_EVENT_IsSame(&event_locator_rem, &event_locator_rec, &is_same_loc);

				if (stat == X_OK )
					stat = XCATALOG_GetPropNumber(cat_handle, prog_handle_rem, E_XCATALOG_PROP_START_TIME, &rem_prog_sttime.time );

				if (stat == X_OK )
					stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME, &rec_prog_sttime.time );

				if (stat == X_OK )
				{
					if(TDATE_Compare( rem_prog_sttime, rec_prog_sttime)==0)
					{
						is_start_time_same = XTRUE;
					}
					else
					{
						is_start_time_same = XFALSE;
					}
				}
			    if((is_same_loc == XTRUE) && (is_start_time_same==XTRUE) \
				    && (prog_handle_rem!=prog_handle) \
				    &&( stat==X_OK) )
			    {
#ifdef XTVSER_FEATURE_EMD_SUPPORT
					XBOOL old_bool;
					XBOOL val = XTRUE;
					/*sabitha:Read the property before setting it*/

					stat = XINFO_Read_Prop_Bool(cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND,&old_bool);
#endif
				    isMatchFound = XTRUE;

				    stat = XINFO_Write_Prop_Bool(
										cat_handle,
										prog_handle,
										E_XCATALOG_PROP_STRATEGY_REMIND,
										XTRUE );
#ifdef XTVSER_FEATURE_EMD_SUPPORT

					if ((stat == X_OK) && ( val != old_bool))
						CATALOG_PropertyUpdatePPVRDB( cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND, &val);
#endif
					/*add the update to the ppvr db here*/

			    }
		    }
        }
		if((stat==X_OK)&&(isMatchFound==XFALSE))
		{
			stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
				E_XCATALOG_PROP_INTERNAL_REMIND_STATUS, (XULONG)E_INTERNAL_REM_NONE, XTRUE);
		}

	}

	XDEBUG_ASSERT(stat == X_OK);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_OnStrategyResumeSet(XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle)
/*!<
  \Description: Handle setting resume recording strategy on/off
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_OnStrategyResumeSet)

    XSTATUS stat = X_OK;
    XPRIORITY prior = E_XPRIORITY_NULL;
	XDURATION last_save_point = 0;
	XBOOL is_resume = XFALSE;
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;	/* program id for milestones information */

	if(stat == X_OK) {
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
			E_XCATALOG_PROP_STRATEGY_RESUME, &is_resume);
	}

    if (is_resume == XTRUE) {
        if ((EVENT_InRecordedState(cat_handle, prog_handle) == XTRUE) &&
			(CATALOG_IsReviewBuffer(cat_handle, prog_handle) == XFALSE) &&
            (EVENT_IsPast(cat_handle, prog_handle) == XFALSE)) {

			XDEBUG_HIGH_REPORT_0(0u,"Set resume record 1");

			if (stat == X_OK) {
				stat = CATALOG_setEventToResumeRecord(cat_handle, prog_handle, XTRUE);
			}

		} else if ((CATALOG_IsReviewBuffer(cat_handle, prog_handle) == XTRUE) &&
                 	(EVENT_IsPast(cat_handle, prog_handle) == XFALSE)) {

			XDEBUG_HIGH_REPORT_0(0u,"Set resume record 2");
			if (stat == X_OK) {
				stat = RB_WaitStop(RB_HANDLE_ILLEGAL);
			}

			/* change event priority */
            if (stat == X_OK) {
				stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PRIORITY, (XULONG *) & prior);
			}
#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined(XTVSER_CONFIG_PROJECT_MOR)
            if ((prior == E_XPRIORITY_LOW) &&(stat == X_OK)) {
				prior = E_XPRIORITY_MID;
				stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PRIORITY, prior, XTRUE);
			}
#endif
			if (stat == X_OK) {
	            stat = CATALOG_SetTempSRBInternal(cat_handle, prog_handle, XTRUE);
			}

        	if (stat == X_OK && ((EVENT_InRecordedState(cat_handle, prog_handle) == XTRUE) ||
               					(EVENT_IsFailed(cat_handle, prog_handle) == XTRUE))) {

				if (stat==X_OK) {
					stat = CATALOG_SetSaveRequestFromRB(cat_handle, prog_handle, XTRUE);
				}
				if (stat == X_OK) {
					stat = CATALOG_setEventToResumeRecord(cat_handle, prog_handle, XTRUE);
				}

			} else if (stat == X_OK) {
				stat = RB_SetSaveItemFromRBInternal(cat_handle, prog_handle, XTRUE);
			}
		}/* if RB.. */
    }    /* if is_resume == TRUE */
    else { /*  <--- is_resume == XFALSE */
        /* If we set to un-resume the record (only works in case recording did not yet start */
        if (((EVENT_IsRecorded(cat_handle, prog_handle) == XTRUE) || (EVENT_IsFailed(cat_handle, prog_handle) == XTRUE)) &&
            (EVENT_InToRecordState(cat_handle, prog_handle) == XTRUE)) {

			if (CATALOG_IsReviewBuffer(cat_handle, prog_handle) == XFALSE) {

				XDEBUG_HIGH_REPORT_0(0u,"Set unresume record 1");

				if (stat == X_OK) {
					stat = CATALOG_SetPropBooleanInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED,XFALSE,XTRUE);
				}

				if (stat == X_OK) {
					stat = CATALOG_setEventToResumeRecord(cat_handle, prog_handle, XFALSE);
				}

			} else { /* <--- the event is a RB event */
				XDEBUG_HIGH_REPORT_0(0u,"Set unresume record 2");
				stat = CATALOG_setEventToResumeRecord(cat_handle, prog_handle, XFALSE);

				if (stat == X_OK) {
					stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
							E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT, (XULONG *)&last_save_point);
				}

				if ((stat == X_OK) && (last_save_point == 0)) {
					/* RB event not saved before - clear saved state */
					stat = RB_ClearSaveItem (cat_handle, prog_handle);
				} else if (stat == X_OK) {
					/* RB event already saved once - clear only the temp SRB flag */
            		stat = CATALOG_SetTempSRBInternal(cat_handle,prog_handle, XFALSE);
				}
			}
		}
    }

	/* retrieve program_id for milestones information */
	if (stat == X_OK){
		stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) &prog_id);
	}

	MIL_LOG_3(stat,	SET_EVENT_STRATEGY_RESUME__XPROGRAM_ID_d_STATUS_d_IS_RESUME_d,
						prog_id, stat, is_resume);

	XDEBUG_HIGH_REPORT_3(0u,"Set event resume strategy:pid:%d,status:%d,is_resume:%d\n",
			prog_id,stat, is_resume);
	XDEBUG_ASSERT(stat == X_OK);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_UpdatePvrProperties (XCATHANDLE cat_handle,
													 XPROGHANDLE prog_handle)
/*!<
  \Description: Handle changes to currently recording event that affect
				the pvr module behaviour.
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_UpdatePvrProperties)

    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL; /* id of changed program */
    XPROGRAM_ID rb_prog_id = XPROGRAM_ID_ILLEGAL; /* id of changed program */
    XTIME current_time = XTIME_NULL;
	/* time where program should start recording. */
    XTIME trigger_time = XTIME_NULL;
    XSTATUS stat = X_OK;
	RECORD_HANDLE record_handle = RECORD_HANDLE_ILLEGAL; /* handle to the record module for the program */
    XCONNECTION rec_xconn;
    RB_HANDLE rb_handle = RB_HANDLE_ILLEGAL;
	XBOOL is_disappeared = XFALSE;
	XDURATION tuneDuration = XDURATION_NULL;
	XDURATION startGuardTime = XDURATION_NULL;
	XDURATION conflictResolutionTime = XDURATION_NULL;

    stat = XCATALOG_GetProgramId(cat_handle, prog_handle, &prog_id);

	if (stat == X_OK) {
        stat = Record_FindByProgram (prog_id, &record_handle);
	}

	if (stat == X_OK) {
        stat = Record_GetXcon(record_handle, &rec_xconn);
    }

	/* get the RB program id for the RB of that program */
	if (stat == X_OK) {
        stat = RB_FindByRecordXcon (rec_xconn, &rb_handle);
	}

	if (stat == X_OK) {
		stat = RB_GetProgram (rb_handle, &rb_prog_id);
	} else if (stat == RB_ERR_NOT_FOUND) {
		stat = X_OK;
	}

    /* Check whether this program is recording */
    if ((stat == X_OK)&&(prog_id!=rb_prog_id))  {
        stat = TDATE_GetCurrent(&current_time);
        /* obtain trigger time when program needs to start recording */
        if (stat == X_OK) {
			/* there is a bug in the SCHEDULER_GetProgramTriggerTime function, that returns
				end time (as a "ghost" event - this prog is recording and not to record),
				so we won't call this: stat = SCHEDULER_GetProgramTriggerTime (prog_id, &trigger_time).

				we will get the start time but ourselves - copied from: SCHEDULER_getProgramTriggerTime */
				/*get start time*/
				if (stat == X_OK) {
					stat = XCATALOG_GetPropNumber (cat_handle,
						prog_handle, E_XCATALOG_PROP_START_TIME_EXTENDED, (XULONG *) & (trigger_time.time));
				}
				/* trigger time for recording event is the (start time - max (pre-tune time, SGT, conflict resolution time)) */
				stat = XSETUP_GetTimeBeforeRecord(&tuneDuration);
				if (stat == X_OK) {
					stat = CATALOG_GetProgStartGuardTime(cat_handle,
						prog_handle, &startGuardTime);
				}
				tuneDuration = max (tuneDuration, startGuardTime);
				if (stat == X_OK) {
					stat = XSETUP_GetConflictResolutionTime (&conflictResolutionTime);
				}
				tuneDuration = max (tuneDuration, conflictResolutionTime);

				trigger_time = TDATE_Add(trigger_time, ( -1) * tuneDuration);
        }

 		if (stat == X_OK)
		{
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_DISAPPEARED, &is_disappeared);
		}

        if (stat == X_OK) {
            if ((TDATE_Compare(current_time, trigger_time) < 0) || (is_disappeared == XTRUE)){
                /* if program has moved to the future and needs to start in a later time - reschedule */
                stat = Record_Stop(record_handle, XTRUE);
            }
        }
    }

    if (stat == RECORD_ERR_NOT_FOUND) {
		stat = X_OK;
    }

    return stat;
}

/*---------------------------------------------------------------------------*/

/*
Now the reminder entry is made hidden when it booked for recording for current event. So there is no copy of reminder
properties to RB is required. so the following function is not required.
*/

#if 0

PRVFUNC XSTATUS CATALOG_CopyRemindPropsToRec (XCATHANDLE cat_handle _in_,
											  XPROGHANDLE prog_handle_remind _in_,
											  XPROGHANDLE prog_handle_rb _in_)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_CopyRemindPropsToRec)

    XSTATUS	stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
    XULONG	rentalPeriod = 0;
    XTIME	fed_time = XTIME_NULL;				/*program deliton time*/
    XPROGRAM_ID	linked_prog_id = XPROGRAM_ID_ILLEGAL;/*linked program id*/
    XPROGRAM_ID	lead_prog_id = XPROGRAM_ID_ILLEGAL;/*linked program id*/
    XBOOL	is_added_as_linked = XFALSE;
    XULONG	winPrice;
    XUCHAR	stringProperty[MAX_STRING_PROPERTY_SIZE];
    XCLIENT_ID	clientID; /*name of booking client of that program*/
    XUSHORT	clientBit = 0;
	XUSHORT	parent_channel_key = 0;
    X_EXT_FLAGS	rem_ext_flags = 0, rb_ext_flags = 0;
    XUCHAR priceString[XCATALOG_PRICE_STRING_MAX_LEN + 1];
	/*updates need to be done to catalog*/
    XUCHAR	rem_updates = UPDATE_DEFAULT, rb_updates = UPDATE_DEFAULT;

	/*0 is default value for ext status,it means al clear*/
    XEVENT_EXT_STATUS rem_ext_status = (XEVENT_EXT_STATUS) 0;
	XEVENT_EXT_STATUS rb_ext_status = (XEVENT_EXT_STATUS) 0;

    XDATA	xca_handle;
    XUSHORT	xca_handle_length;
    XUCHAR	xca_handle_data[MAX_STRING_PROPERTY_SIZE];

#ifdef	XTVSER_CONFIG_PROJECT_DIRECTV	/*in DirecTV series id is string*/
    XUCHAR ser_id_char[MW_MAX_SERIES_ID_SIZE];
	XDATA ser_id;
	ser_id.data = ser_id_char;
	ser_id.length = MW_MAX_SERIES_ID_SIZE;
#else
    XULONG	ser_id;								/*series id*/
#endif
	XULONG gpCorrection=0;

	XBOOL is_rem_series = XFALSE; /* is remind program strategy is series */
	XBOOL is_rem_link = XFALSE; /* is remind program strategy is link */

    if (stat == X_OK)
	{
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }


	if (stat == X_OK) {
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle_remind,E_XCATALOG_PROP_STRATEGY_SERIES,&is_rem_series);
    }
	if (stat == X_OK) {
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle_remind,E_XCATALOG_PROP_STRATEGY_LINK,&is_rem_link);
	}

    if ((stat == X_OK) && (is_rem_link == XTRUE)) {
        stat = CATALOG_SetPropBooleanInternal (cat_handle,prog_handle_rb,E_XCATALOG_PROP_STRATEGY_LINK,XTRUE,XTRUE);
    }

    if ((stat == X_OK) && (is_rem_series == XTRUE)) {
		stat = CATALOG_SetPropBooleanInternal (cat_handle,prog_handle_rb,E_XCATALOG_PROP_STRATEGY_SERIES,XTRUE,XTRUE);
    }

	/* If it's a linked program, copy link information */
    if ((stat == X_OK) && (is_rem_link == XTRUE)) {

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle_remind, E_XCATALOG_PROP_LINK_ID, (XULONG *) & linked_prog_id);

        if (stat == X_OK)

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle_rb, E_XCATALOG_PROP_LINK_ID, (XULONG)linked_prog_id, XTRUE);


        if (stat == X_OK)

            stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle_remind, E_XCATALOG_PROP_ADDED_AS_LINKED,
				(XULONG *) & is_added_as_linked);

        if (stat == X_OK)

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle_rb, E_XCATALOG_PROP_ADDED_AS_LINKED,
				(XULONG)is_added_as_linked, XTRUE);


        if (stat == X_OK)

            stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle_remind, E_XCATALOG_PROP_LEAD_ID, (XULONG *) & lead_prog_id);

        if (stat == X_OK)

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle_rb, E_XCATALOG_PROP_LEAD_ID, (XULONG)lead_prog_id, XTRUE);

#ifdef	XTVSER_CONFIG_PROJECT_DIRECTV	/*in DirecTV series id is string*/
		if (stat == X_OK)

            stat = XCATALOG_GetPropData (cat_handle,
				prog_handle_remind, E_XCATALOG_PROP_SERIES_ID, &ser_id);

        if (stat == X_OK)

            stat = CATALOG_SetPropDataInternal (cat_handle,
				prog_handle_rb, E_XCATALOG_PROP_SERIES_ID, (XCDATA*)&ser_id, XTRUE);
#else
        if (stat == X_OK)

            stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle_remind, E_XCATALOG_PROP_SERIES_ID, (XULONG *) & ser_id);

        if (stat == X_OK)

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle_rb, E_XCATALOG_PROP_SERIES_ID, (XULONG)ser_id, XTRUE);

#endif	/*XTVSER_CONFIG_PROJECT_DIRECTV*/
    }


    if (stat == X_OK)

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle_remind, E_XCATALOG_PROP_RENTAL_PERIOD,
			(XULONG *) & rentalPeriod);

    if (stat == X_OK)

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle_rb, E_XCATALOG_PROP_RENTAL_PERIOD, (XULONG)rentalPeriod, XTRUE);

    if (stat == X_OK) {
        fed_time.milli = 0;

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle_remind, E_XCATALOG_PROP_EXPIRATION_TIME, (XULONG *) & fed_time.time);

    }
    if (stat == X_OK)

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle_rb, E_XCATALOG_PROP_EXPIRATION_TIME, (XULONG)fed_time.time, XTRUE);
#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined(XTVSER_CONFIG_PROJECT_MOR)
    if (stat == X_OK)

        stat = XCATALOG_GetPropString (cat_handle,
			prog_handle_remind, E_XCATALOG_PROP_VIDEO_PLUS_CODE,
			(XUCHAR *) & stringProperty);

    if (stat == X_OK)

        stat = CATALOG_SetPropStringInternal (cat_handle,
			prog_handle_rb, E_XCATALOG_PROP_VIDEO_PLUS_CODE, (XUCHAR *)stringProperty, XTRUE);

    if (stat == X_OK)

        stat = XCATALOG_GetPropString (cat_handle,
			prog_handle_remind, E_XCATALOG_PROP_SPECIAL_MSG, (XUCHAR *) & stringProperty);
    if (stat == X_OK)

        stat = CATALOG_SetPropStringInternal (cat_handle,
			prog_handle_rb, E_XCATALOG_PROP_SPECIAL_MSG, (XUCHAR *)stringProperty, XTRUE);
    if(stat == X_OK)

          stat = XCATALOG_GetPropString(cat_handle,prog_handle_remind, E_XCATALOG_PROP_PRICE_STR,(XUCHAR *)& priceString);
    if(stat == X_OK)

          stat = CATALOG_SetPropStringInternal(cat_handle,prog_handle_rb, E_XCATALOG_PROP_PRICE_STR,priceString,XFALSE);

#endif
    if (stat == X_OK)

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle_remind, E_XCATALOG_PROP_WIN_PRICE, (XULONG *) & winPrice);

    if (stat == X_OK)

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle_rb, E_XCATALOG_PROP_WIN_PRICE, (XULONG)winPrice, XTRUE);

    if (stat == X_OK)

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle_remind, E_XCATALOG_PROP_BOOKING_CLIENT_ID, &clientID);

    if (stat == X_OK)

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle_rb, E_XCATALOG_PROP_BOOKING_CLIENT_ID, clientID, XTRUE);

    if (stat == X_OK)

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle_remind, E_XCATALOG_PROP_CLIENT_BITS, (XULONG *) & clientBit);

    if (stat == X_OK)

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle_rb, E_XCATALOG_PROP_CLIENT_BITS, clientBit, XTRUE);


   if ((stat == X_OK) && (CATALOG_IsNotImplemented(E_XCATALOG_PROP_GP_CORRECTION) == XFALSE)) {
          stat = XCATALOG_GetPropNumber (cat_handle,
		    	prog_handle_remind, E_XCATALOG_PROP_GP_CORRECTION, (XULONG *) & gpCorrection);

       if (stat == X_OK)
          stat = CATALOG_SetPropNumberInternal (cat_handle,
		    	prog_handle_rb, E_XCATALOG_PROP_GP_CORRECTION, gpCorrection, XTRUE);
     }

    /*	if (stat==X_OK)
            stat=XCATALOG_GetPropNumber (cat_handle,
				prog_handle_remind,E_XCATALOG_PROP_PPVMAN_ID,&ppv_man_id);
    	if (stat==X_OK)
            stat=CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle_rb,E_XCATALOG_PROP_PPVMAN_ID,ppv_man_id);
    */

    if (stat == X_OK)

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle_remind, E_XCATALOG_PROP_CA_SERV_DATA_LENGTH,
			(XULONG *) & xca_handle_length);

    xca_handle.data = (XUCHAR*)xca_handle_data;

	XDEBUG_ASSERT(xca_handle_length<=MAX_STRING_PROPERTY_SIZE);

    xca_handle.length = xca_handle_length;

    if (stat == X_OK)

        stat = XCATALOG_GetPropData (cat_handle,
			prog_handle_remind, E_XCATALOG_PROP_CA_SERV_DATA, &xca_handle);

    if (stat == X_OK)

        stat = CATALOG_SetPropDataInternal (cat_handle,
		prog_handle_rb, E_XCATALOG_PROP_CA_SERV_DATA, (XCDATA *) & xca_handle, XTRUE);

    if (stat == X_OK)

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle_rb, E_XCATALOG_PROP_CA_SERV_DATA_LENGTH, xca_handle.length,
			XTRUE);

    if (stat == X_OK)

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle_remind, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & rem_ext_flags);

    if (stat == X_OK)

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle_rb, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG *) & rb_ext_flags);

    if ((stat == X_OK) && (EXT_FLAGS_IS_OPPV(rem_ext_flags))) {
        EXT_FLAGS_SET_OPPV(rb_ext_flags);
    }
    if (stat == X_OK)

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle_rb, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, rb_ext_flags, XTRUE);


    if (stat == X_OK)

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle_remind, E_XCATALOG_PROP_UPDATES_TEMPORARY, (XULONG *) & rem_updates);

    if (stat == X_OK)

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle_rb, E_XCATALOG_PROP_UPDATES_TEMPORARY, (XULONG *) & rb_updates);

    if ((stat == X_OK) && (UPDATE_IS_PPV(rem_updates))) {
        UPDATE_SET_PPV(rb_updates);
    }



    if (stat == X_OK)

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle_rb, E_XCATALOG_PROP_UPDATES_TEMPORARY, rb_updates, XTRUE);


    if (stat == X_OK)

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle_remind, E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY,
			(XULONG *) & rem_ext_status);

    if (stat == X_OK)

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle_rb, E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY,
			(XULONG *) & rb_ext_status);

    if ((stat == X_OK) && (EXT_STAT_IS_TAPING_ALLOWED(rem_ext_status))) {
        EXT_STAT_SET_TAPING_ALLOWED(rb_ext_status);
    }
    if ((stat == X_OK) && (EXT_STAT_IS_CA_VIEWED(rem_ext_status))) {
        EXT_STAT_SET_CA_VIEWED(rb_ext_status);
    }
    if ((stat == X_OK) && (EXT_STAT_IS_SCHEDULE_CHANGED(rem_ext_status))) {
        EXT_STAT_SET_SCHEDULE_CHANGED(rb_ext_status);
    }
#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined(XTVSER_CONFIG_PROJECT_MOR)
    if ((stat == X_OK) && (EXT_STAT_IS_PARENT_EVENT_VALID(rem_ext_status))) {

        EXT_STAT_SET_PARENT_EVENT_VALID(rb_ext_status);

        if (stat == X_OK)
		{
			stat = XCATALOG_GetPropNumber (cat_handle, prog_handle_remind, E_XCATALOG_PROP_PARENT_CHANNEL_KEY,
					(XULONG *)&parent_channel_key);
		}
        if (stat == X_OK)
		{
			stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle_rb, E_XCATALOG_PROP_PARENT_CHANNEL_KEY,
					parent_channel_key, XTRUE);
		}
    }
#endif
    if (stat == X_OK)

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle_rb, E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY, rb_ext_status, XTRUE);

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return stat;
}


#endif

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_IsPlatformHDcapable (XBOOL *isHDcapable)
/*!<
  \Description: Checks if platform is HD capable
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CATALOG_IsPlatformHDcapable)

	XSTATUS				stat = X_OK;
	XPLATFORM_INFO		platform_info;

	*isHDcapable = XFALSE;

	if (stat == X_OK) {
		stat = XMW_GetPlatformInfo(&platform_info);
	}
	if ((stat == X_OK) && (platform_info.is_video_HD_capable == XTRUE)) {
		*isHDcapable = XTRUE;
	}
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_setEventToRecord(XCATHANDLE cat_handle,
										 XPROGHANDLE prog_handle,
										 XBOOL is_set)
/*!<
  \Description: Handle setting record strategy on/off
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_setEventToRecord)

    XSTATUS stat = X_OK;
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;	/*program id*/
	RECORD_HANDLE rec_handle = RECORD_HANDLE_ILLEGAL; /* handle to the recording object of the program */

    if (is_set) {
        /* Change status properties to mark event as to be recorded*/
        if (stat == X_OK)

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG)E_XEVENT_STAT_RECORD,
				XFALSE);

        if (stat == X_OK)

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,
				(XULONG) E_INTERNAL_REC_TO_RECORD, XTRUE);

    }
    else {
        if (EVENT_InRecordingState(cat_handle, prog_handle)) {
            /*if program is recording or req to rec, needs to stop its recording*/
            if (stat == X_OK) {

                stat = XCATALOG_GetProgramId (
					cat_handle, prog_handle, &prog_id);

            }
			/* search for program in the record module */
            if (stat == X_OK) {
                stat = Record_FindByProgram (prog_id, &rec_handle);
			}
            if (stat == X_OK) {
                stat = Record_Stop(rec_handle, XFALSE);
            } else if (stat == RECORD_ERR_NOT_FOUND) {
				/* if program not found ignore error status */
				stat = X_OK;
			}
        }
        else {
            /* Set internal status only -
			external status might be set as reminder. */
            if (stat == X_OK) {

                stat = CATALOG_SetPropNumberInternal (
					cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,
					(XULONG) E_INTERNAL_REC_NONE, XTRUE);

            }

            /* If the event is Part of Series SignUp then Remove it out of Series */
            if (stat == X_OK)
            {
                stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_SIGNUP_HANDLE_ID, 0, XFALSE);
            }
            if (stat == X_OK)
            {
                stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_SIGNUP_HANDLE_ROW, 0, XFALSE);
            }
        }
    }

    return stat;
}



/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_setEventToResumeRecord(XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle,
											   XBOOL is_set)
/*!<
  \Description: Handle setting resume record strategy on/off
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_setEventToResumeRecord)

    XSTATUS stat = X_OK;
    XUCHAR updates = UPDATE_DEFAULT;  /*updates need to be done to catalog*/
    XPRIORITY prior = E_XPRIORITY_NULL;

    if (is_set) {
        /* Set event as temporary since there might be conflicts for that event.*/
        if (stat == X_OK) {
            stat = XCATALOG_GetPropU8 (cat_handle, prog_handle,
                E_XCATALOG_PROP_UPDATES_TEMPORARY, (XULONG *) &updates);
        }

	if (stat == X_OK) {
		UPDATE_SET_TEMP(updates);
		stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
				E_XCATALOG_PROP_UPDATES_TEMPORARY, updates, XFALSE);
	}
        /* Change only internal status for triggering scheduler. */
        if (stat == X_OK) {
            stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
                E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG) E_INTERNAL_REC_TO_RECORD, XFALSE);
        }
        /* reset priority to regular */
        if (stat == X_OK) {
            stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
                E_XCATALOG_PROP_PRIORITY, (XULONG *) &prior);
        }
        if (prior == E_XPRIORITY_LOW) {
            prior = E_XPRIORITY_MID;
            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_PRIORITY, prior, XFALSE);
        }

    }
    else { //is_set = XFALSE
        /* Unset status and temp flag. No need to unset priority
		change since event is already recorded. */
        if (stat == X_OK) {

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,
				(XULONG) E_INTERNAL_REC_RECORDED, XFALSE);

			}

			if (stat == X_OK) {

				stat = XCATALOG_GetPropU8 (cat_handle,
					prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, &updates);

			}
			if (stat == X_OK) {
				UPDATE_CLR_TEMP(updates);

				stat = CATALOG_SetPropNumberInternal (cat_handle,
					prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, updates, XFALSE);

			}

    }

    /* Refresh DB */
    if (stat == X_OK) {
        stat = CATALOG_CommitItem (cat_handle, prog_handle, E_COMMIT_CHANGE_SORT);
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
/** @brief Check if priority is within the client limits
    @param[in] cat_handle
    @param[in] val
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PRVFUNC XSTATUS CATALOG_CheckPriorityBoundaries(_in_ XCATHANDLE	cat_handle, _in_ XULONG val)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CATALOG_CheckPriorityBoundaries)

	XCLIENT_ID	client_id = XCLIENT_ILLEGAL_ID;
	XULONG		max_priority;
	XULONG		min_priority;
	XSTATUS		stat = X_OK;

	stat = XCATALOG_GetClient(cat_handle, &client_id);										XERR_GO(stat == X_OK);
	stat = XCLIENT_GetPropNumber(client_id, E_XCLIENT_PROP_MAX_PRIORITY, &max_priority);	XERR_GO(stat == X_OK);
	stat = XCLIENT_GetPropNumber(client_id, E_XCLIENT_PROP_MIN_PRIORITY, &min_priority);	XERR_GO(stat == X_OK);

	if ( (val < min_priority) || (val > max_priority) )
	{
		stat = E_CATALOG_CANT_SET_PROP;
		XERR_GO(stat == X_OK);
	}

	XDEBUG_EXIT_POINT;
    return(stat);
}

/*---------------------------------------------------------------------------*/
/** @brief
    @param[in] cat_handle
    @param[in] prog_handle
    @param[in] val
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PRVFUNC XSTATUS CATALOG_SetDiskQuotaId(_in_ XCATHANDLE	cat_handle,
									   _in_ XPROGHANDLE prog_handle,
									   _in_ XULONG		val)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetDiskQuotaId)

	XRCM_CONFLICT_PARAMS_HANDLE	conflict_params;
	XRCM_CONFLICT_HANDLE		conflictHandle;
	XPROGRAM_ID	prog_id;
	XCLIENT_ID	client_id;
	XQUOTA_ID	old_quota_id;
	XBOOL		quota_is_initialized;
	XBOOL		quota_is_present;
	XBOOL		isConflicted;
	XULONG		prog_size = 0;
	XSTATUS		stat;

	stat = XQUOTA_IsPresent(val, &quota_is_present);						XERR_GO(stat == X_OK);
	stat = (quota_is_present == XFALSE) ? E_CATALOG_CANT_SET_PROP : stat;	XERR_GO(stat == X_OK);

	if (EVENT_IsRecorded(cat_handle, prog_handle) == XTRUE)
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_SIZE_KB, &prog_size);
		XERR_GO(stat == X_OK);
	}
	if (EVENT_IsRecording(cat_handle, prog_handle) == XTRUE)
	{
		stat = CATALOG_GetProgramSizeInKB(cat_handle, prog_handle, &prog_size);
		if (stat != X_OK)
		{	/* If it is tuner holder, then it has no file, so can get anything error here */
			prog_size = 0;
			stat = X_OK;
		}
	}

	/* If quota_id is being changed to the original value, don't check if there's enough space, and return X_OK */
	stat = XCATALOG_IsPropInitialized(cat_handle,prog_handle, E_XCATALOG_PROP_DISK_QUOTA_ID, &quota_is_initialized);
	XERR_GO(stat == X_OK);
	if (quota_is_initialized == XTRUE)
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_DISK_QUOTA_ID, &old_quota_id);
		XERR_GO(stat == X_OK);
		prog_size = (old_quota_id == (XQUOTA_ID)val) ? 0 : prog_size;
	}

	if (prog_size > 0)
	{
		stat = XCATALOG_GetClient(cat_handle, &client_id);						XERR_GO(stat == X_OK);
		stat = XCATALOG_GetProgramId(cat_handle, prog_handle, &prog_id);		XERR_GO(stat == X_OK);
		stat = XRCM_CreateConflictParams(&conflict_params);						XERR_GO(stat == X_OK);
		stat = XRCM_SetConflictType	(conflict_params, E_XRCM_TYPE_DISK_SAVE);	XERR_GO(stat == X_OK);
		stat = XRCM_SetProgramId	(conflict_params, prog_id);					XERR_GO(stat == X_OK);
		stat = XRCM_SetTargetQuota	(conflict_params, val);						XERR_GO(stat == X_OK);

		stat = XRCM_GetConflictHandle(conflict_params, client_id, &conflictHandle, &isConflicted);
		if (stat == X_OK)
		{
			stat = XRCM_ReleaseConflictParams(conflict_params);					XERR_GO(stat == X_OK);
			stat = (isConflicted == XTRUE) ? E_CATALOG_CANT_SET_PROP : stat;
		}
		else
		{	/*	in case this part of the code is run BEFORE rcm_run,
					the status the function	XRCM_GetConflictHandle returns XSTATUS_NOT_INITIALIZED. */
			stat = (stat == XSTATUS_NOT_INITIALIZED) ? X_OK : stat;
		}
	}

	XDEBUG_EXIT_POINT;
    return(stat);
}

/*---------------------------------------------------------------------------*/
/** @brief
    @param[in] cat_handle
    @param[in] prog_handle
    @param[in] old_booking_stat
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PRVFUNC XSTATUS CATALOG_SetNewScheduledEventStatus(_in_ XCATHANDLE	cat_handle,
												   _in_ XPROGHANDLE prog_handle,
												   _in_ XULONG		old_booking_stat)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetNewScheduledEventStatus)

	XSTATUS	stat;
	XULONG	booking_stat;
	XULONG	internal_record_stat;
	XBOOL	is_failed,is_prevDel_currSFRB =XFALSE;
	XULONG	content_stat;
	XULONG  record_booking_stat;
	XULONG  remind_booking_stat;


	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_BOOKING_STATUS, &booking_stat);
	XERR_GO(stat == X_OK);

	/*cq479439 fix*/
	is_prevDel_currSFRB = CATALOG_isPrevDelAndCurrentSFRB(cat_handle,prog_handle);

	if(is_prevDel_currSFRB)
	{
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CLIENT_BOOKING_DELETED, (XULONG)XFALSE, XTRUE);
		is_prevDel_currSFRB=XFALSE;
		XERR_GO(stat == X_OK);
	}
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, &internal_record_stat);
	XERR_GO(stat == X_OK);

	CATALOG_GetNewScheduledEventStatus(booking_stat, internal_record_stat, &is_failed,
											   &content_stat, &record_booking_stat, &remind_booking_stat);
	/* set calculated values to DB */
	stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, E_XCATALOG_PROP_IS_FAILED,is_failed,XFALSE);
	XERR_GO(stat == X_OK);
	stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, content_stat, XFALSE);
	XERR_GO(stat == X_OK);
	stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, record_booking_stat, XFALSE);
	XERR_GO(stat == X_OK);
	stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_REMINDER_BOOKING_STATUS, remind_booking_stat, XFALSE);
	XERR_GO(stat == X_OK);

	XDEBUG_EXIT_POINT;
    return(stat);
}


/*---------------------------------------------------------------------------*/
/** @brief Read the extended event information of 4KBytes from two properties (1K + 3K)
			in the Xinfo DB.
    @param[in] cat_handle
    @param[in] prog_handle
    @param[out] data
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
 */
/*---------------------------------------------------------------------------*/
#ifdef XTVSER_CONFIG_EXTENDED_EVENT_INFO_4KBYTES

PRVFUNC XSTATUS CATALOG_Get4KBExtendedEventInfo(XCATHANDLE cat_handle,
									  XPROGHANDLE prog_handle,
									  XDATA* data)
{

	XDEBUG_DEFINE_FUNC(CATALOG_Get4KBExtendedEventInfo)
	XSTATUS stat = X_OK;
	XUSHORT actual_length = 0;
	XUCHAR *actual_data = 0;

	XDEBUG_HIGH_REPORT_3(0u, "Getting ext evt info. Len = %d prog handle = %d caat handle = %d", data->length, prog_handle, cat_handle);

	if (data->length <= (XUSHORT)XINFO_EXTENDED_INFO_PROP_1_LEN)
	{
		/* only need to get the first property. */
		stat = XINFO_Read_Prop_Data(cat_handle, prog_handle, E_XCATALOG_PROP_EXTENDED_EVENT_INFO, data);
	}
	else
	{
		/* length > 1024 bytes, therefore need to read both the properties */
		/* save the actual length and pointer to the data */
		actual_length = data->length;
		actual_data = data->data;

		/* read the first 1024 bytes */
		data->length = XINFO_EXTENDED_INFO_PROP_1_LEN;
		stat = XINFO_Read_Prop_Data(cat_handle, prog_handle, E_XCATALOG_PROP_EXTENDED_EVENT_INFO, data);

		/*to read the remainder of the data, set the length suitably and then point to the correct area in the buffer */
		if (stat == X_OK)
		{
			data->length = actual_length - (XUSHORT)XINFO_EXTENDED_INFO_PROP_1_LEN;
			data->data = data->data + XINFO_EXTENDED_INFO_PROP_1_LEN;
			stat = XINFO_Read_Prop_Data(cat_handle, prog_handle, E_XCATALOG_PROP_EXTENDED_EVENT_INFO_ADDITIONAL, data);
		}

		/* restore the actual length and the data pointer*/
		data->data = actual_data;
		data->length = actual_length;
	}

	XDEBUG_HIGH_REPORT_4(0u, "AFTER Getting ext evt info.stat = %d for Len = %d prog handle = %d caat handle = %d", stat, data->length, prog_handle, cat_handle);

	return stat;

}
#endif

/*---------------------------------------------------------------------------*/
/** @brief Write the extended event information of 4KBytes into two properties (1K + 3K)
			in the Xinfo DB.
    @param[in] cat_handle
    @param[in] prog_handle
    @param[in] old_booking_stat
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
 */
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_Set4KBExtendedEventInfo(XCATHANDLE cat_handle,
   	                                  XPROGHANDLE prog_handle,
   	                                  XDATA* data)
{

#ifdef XTVSER_CONFIG_EXTENDED_EVENT_INFO_4KBYTES
	XDEBUG_DEFINE_FUNC(CATALOG_Set4KBExtendedEventInfo)
	XSTATUS stat = X_OK;
	XUSHORT actual_length = 0;
	XUCHAR *actual_data = 0;

	XDEBUG_HIGH_REPORT_3(0u, "setting ext evt info. Len = %d prog handle = %d caat handle = %d", data->length, prog_handle, cat_handle);

	if (data->length <= (XUSHORT)XINFO_EXTENDED_INFO_PROP_1_LEN)
	{
		/* only need to set the first property. */
		stat = XINFO_Write_Prop_Data(cat_handle, prog_handle, E_XCATALOG_PROP_EXTENDED_EVENT_INFO, data);
		/* add the update to the ppvr db here*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
		if (stat == X_OK)
			CATALOG_PropertyUpdatePPVRDB(cat_handle,prog_handle,E_XCATALOG_PROP_EXTENDED_EVENT_INFO, data);

#endif
	}
	else
	{
		/* length > 1024 bytes, therefore need to write to both the properties */
		/* save the actual length and pointer to the data */
		actual_length = data->length;
		actual_data = data->data;

		/* store the first 1024 bytes */
		data->length = XINFO_EXTENDED_INFO_PROP_1_LEN;
		stat = XINFO_Write_Prop_Data(cat_handle, prog_handle, E_XCATALOG_PROP_EXTENDED_EVENT_INFO, data);
#ifdef XTVSER_FEATURE_EMD_SUPPORT
		if (stat == X_OK)
			CATALOG_PropertyUpdatePPVRDB(cat_handle,prog_handle,E_XCATALOG_PROP_EXTENDED_EVENT_INFO, data);
#endif
		/* add the update to the ppvr db here*/


		/*to write the remainder of the data, set the length suitably and then point to the correct area in the buffer */
		if (stat == X_OK)
		{
			data->length = actual_length - (XUSHORT)XINFO_EXTENDED_INFO_PROP_1_LEN;
			data->data = data->data + XINFO_EXTENDED_INFO_PROP_1_LEN;
			stat = XINFO_Write_Prop_Data(cat_handle, prog_handle, E_XCATALOG_PROP_EXTENDED_EVENT_INFO_ADDITIONAL, data);
		/* add the update to the ppvr db here*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
		if (stat == X_OK)
			CATALOG_PropertyUpdatePPVRDB(cat_handle,prog_handle,E_XCATALOG_PROP_EXTENDED_EVENT_INFO_ADDITIONAL, data);
#endif
		}
		/* restore the actual length and the data pointer*/
		data->data = actual_data;
		data->length = actual_length;
	}

	XDEBUG_HIGH_REPORT_4(0u, "AFTER Setting ext evt info.stat = %d for Len = %d prog handle = %d caat handle = %d", stat, data->length, prog_handle, cat_handle);

	return stat;
#endif /*XTVSER_CONFIG_EXTENDED_EVENT_INFO_4KBYTES */
	return X_OK;
}

/*----------------------------------------------------------------------------*/
/** @brief check if the event was previously deleted during ongoing recording and reinitiated again by user.
    @param[in] cat_handle
    @param[in] prog_handle
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PRVFUNC XBOOL CATALOG_isPrevDelAndCurrentSFRB(_in_ XCATHANDLE			cat_handle,
											  _in_ XPROGHANDLE		prog_handle)
/*----------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;
	XBOOL is_sfrb= XFALSE;
	XBOOL is_del= XFALSE;
	XBOOL ret_val = XFALSE;

	XDEBUG_DEFINE_FUNC(CATALOG_isPrevDelAndCurrentSFRB)

	stat = XCATALOG_GetPropBool (cat_handle,
								 prog_handle,
								 E_XCATALOG_PROP_CLIENT_BOOKING_DELETED,
								 &is_del);
	XERR_GO(stat == X_OK);

	stat = XCATALOG_GetPropBool (cat_handle,
								 prog_handle,
								 E_XCATALOG_PROP_SAVE_FROM_RB,
								 &is_sfrb);
	XERR_GO(stat == X_OK);


	if((is_del == XTRUE) && (is_sfrb == XTRUE))
	{
		ret_val = XTRUE;
	}

	XDEBUG_EXIT_POINT;

	return ret_val;

}

#ifdef XTVSER_FEATURE_EMD_SUPPORT
PRVFUNC XSTATUS CATALOG_PropertyUpdatePPVRDB(XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XCATALOG_PROP prop_num ,
											 void* data)
{
	/*get  the session handle*/
	/*is this property part of ppvr db properties*/
	/*If the session handle is valid and the property update need to be sent to ppvrdb*/
	XDEBUG_DEFINE_FUNC(CATALOG_PropertyUpdatePPVRDB);
	XULONG sessionHdl= DBP_INVALID_SESSION_HANDLE;
	XSTATUS stat=X_OK;
	DBP_XTV_CONTENT_PROPERTY prop_list;
	DBP_XTV_CONTENT_ELEMENT property_content;
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;

	/*to get the property type and length to parse the inupt data parameter*/
	XUSHORT	prop_max_len=0;
	XPROP_TYPE prop_type= E_XPROP_TYPE_UNDEF;

	XULONG	val_array[2]={0,0}; /*array to get the 2 XI64 longs from DB */

    /* A property of interest to data provider is updated,and will be written to  xdb as well */
    /* Mark the record as a dirty record, with updates for DP interested properties */

    if ((DBP_IsXTVPropertyUpdateSupported(prop_num) == XTRUE) || CATALOG_IsPPVRUpdateRequired(prop_num))
    {
        XINFO_Commit_Update_To_DP(cat_handle,prog_handle);
    }

    /* Do not update to DP for dp->xtv synchronisation */
    if( CATALOG_IsDPSyncInProgress())
        return X_OK;
    if(CATALOG_IsSignUPDelInProgress()) return X_OK;

	if (XFALSE ==  CATALOG_IsPPVRUpdateRequired(prop_num))
		return X_OK;

	XDEBUG_LOW_REPORT_1(0,"PROPERTY to be notified to ppvr %d \n",prop_num);

	/*Get the program id*/
	if (stat == X_OK)
		stat = XCATALOG_GetProgramId(cat_handle,prog_handle,&prog_id);

	XDEBUG_LOW_REPORT_1(0,"Program ID is %d \n",prog_id);

	/*get the property type from xdb and fillup the right structure variable*/
	if (stat == X_OK)
		stat = XINFO_GetPropInfo(cat_handle,prop_num,&prop_max_len,&prop_type);

	if (stat == X_OK)
	{
		XDEBUG_LOW_REPORT_2(0,"PROPERTY type and length to be notified to ppvr %d,length =%d \n",
				prop_type,prop_max_len);

		switch(prop_type)
		{

			case E_XPROP_TYPE_ULONG    :
			case E_XPROP_TYPE_LONG     :
				/*check the length of the property*/
				if (prop_max_len <= 1) {
					/*this is a single long/ulong property*/
					/* code */
					prop_list.property_value.integer_value =*((XULONG*)data);
					XDEBUG_LOW_REPORT_1(0,"prop_list.property_value.integer_value %d \n",
							prop_list.property_value.integer_value);

				}
				else {
					if (prop_max_len == 2) {
						/*this is a 64 bit value*/
						XI64GetLong(data, (XLONG*)&val_array[0], &val_array[1]);
						prop_list.property_value.dbp_xi64.val[0] =val_array[0];
						prop_list.property_value.dbp_xi64.val[1] =val_array[1];

					}
					else
					{

						XDEBUG_ASSERT_ZERO("Invalid data type:ULONG/LONG type, with length greater than 2");
				}
				}

				break;
#if 0
			case E_XPROP_TYPE_LONG     :
				/*check the length of the property*/
				if (prop_max_len <= 1) {
					/*this is a single long/ulong property*/
					/* code */
					prop_list.property_value.integer_value =*((XLONG*)data);
					XDEBUG_LOW_REPORT_1(0,"prop_list.property_value.integer_value %d \n",
							prop_list.property_value.integer_value);

				}
				else if (prop_max_len == 2){
					/*this is a 64 bit value*/
					/*this is a 64 bit value*/
					XI64GetLong(data, (XLONG*)&val_array[0], &val_array[1]);
					prop_list.property_value.int64_value.DontUseIt[0] =val_array[0];
					prop_list.property_value.int64_value.DontUseIt[1] =val_array[1];
				} else
						XDEBUG_ASSERT_ZERO("Invalid data type:ULONG type, with length greater than 2");
				break;
#endif

			case E_XPROP_TYPE_USHORT   :
			case E_XPROP_TYPE_SHORT    :
				/*check the length of the property*/
				if (prop_max_len <= 1) {
					/*this is a single long/ulong property*/
					/* code */
					prop_list.property_value.integer_value =*((XUSHORT*)data);
					XDEBUG_LOW_REPORT_1(0,"prop_list.property_value.integer_value %d \n",
							prop_list.property_value.integer_value);


				}
				else
						XDEBUG_ASSERT_ZERO("Invalid data type: USHORT type, with length greater than 1");
				break;
#if 0
			case E_XPROP_TYPE_SHORT    :
				/*check the length of the property*/
				if (prop_max_len <= 1) {
					/*this is a single long/ulong property*/
					/* code */
					prop_list.property_value.integer_value =*((XSHORT*)data);
					XDEBUG_LOW_REPORT_1(0,"prop_list.property_value.integer_value %d \n",
							prop_list.property_value.integer_value);


				}
				break;
#endif
			case E_XPROP_TYPE_UCHAR    :
			case E_XPROP_TYPE_CHAR     :
				if (prop_max_len <= 1) {
					prop_list.property_value.integer_value = *((XULONG*)data);
					XDEBUG_LOW_REPORT_1(0,"prop_list.property_value.integer_value %d \n",
							prop_list.property_value.integer_value);
				}
				else
				{
					/*this is a data property*/
					prop_list.property_value.priv_value.priv_value = (void *)((XCDATA*)data)->data;
                    prop_list.property_value.priv_value.size = (XULONG)((XCDATA*)data)->length;
				}
				break;
			case E_XPROP_TYPE_STRING   :
				prop_list.property_value.char_value.char_value = (XUCHAR*)data;
				break;


			case E_XPROP_TYPE_BOOLEAN:
				prop_list.property_value.integer_value =*((XULONG*)data);
				XDEBUG_LOW_REPORT_1(0,"prop_list.property_value.integer_value %d \n",
						prop_list.property_value.integer_value);
				break;

			default:
				XDEBUG_ASSERT_ZERO("Invalid data type");
				stat = X_ERROR;
				break;
		}

        if (stat == X_OK)
        {
            prop_list.pvr_property_id = prop_num;
            property_content.num_of_properties = 1;
            property_content.content_property = &prop_list;

            /*check if the session handle is valid*/
            stat = XCATALOG_GetPVRDBSessionHandle(&sessionHdl);
            if (DBP_INVALID_SESSION_HANDLE  != sessionHdl)
            {
                /*fill up the property list */
                stat = DBP_UpdatePropertyInSession(sessionHdl,prog_id,&property_content);
                XDEBUG_LOW_REPORT_1(0,"XTV property updated to pvr, status %d \n",stat);
            }
#ifdef ENABLE_SINGLE_XTV_PROPERTY_UPDATE_TO_PVRDB
            else
            {
                XDEBUG_LOW_REPORT_2(0,"PVR property to be updated, xtv property : %d, prog_id : %d \n",
                                                                    prop_list.pvr_property_id,prog_id);
                stat = DBP_UpdateIndividualProperty(prog_id,&property_content);
                XDEBUG_LOW_REPORT_1(0,"XTV property updated to pvr, status %d \n",stat);
            }
#endif
        }
	}
	return X_OK;
}
#endif

PUBFUNC XSTATUS XCATALOG_GetEventLoc (_in_ XCATHANDLE cat_handle ,
                                     _in_ XPROGHANDLE prog_handle ,
                                     _out_ XLOCATOR_EVENT *event_locator )
{
	return CATALOG_GetEventRef (cat_handle, prog_handle, event_locator);
}

/* EOF */

