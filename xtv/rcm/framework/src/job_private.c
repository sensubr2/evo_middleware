/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file implements functions which are common to
    all job types and are RCM internal.


\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h"
#include "rcm.h"
#include "jobs_api.h"
#include "job.h"
#include "job_private.h"
#include "job_factory.h"
#include "job_resources.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE ("job_private.c", RCM)

typedef enum _PRIMITIVE_VARIANT{
	E_PRIMITIVE_UNDEF = 0,
	E_PRIMITIVE_SIGNED,
	E_PRIMITIVE_UN_SIGNED,
	E_PRIMITIVE_LAST
}PRIMITIVE_VARIANT;

/*****************************************************************************\
  \ Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/*****************************************************************************\
  \Function prototypes
\*****************************************************************************/

PRVFUNC XULONG PropValToLong(
	_in_	RCM_JOB_PROPERTY_VALUE	*p_prop_val,
	_out_	PRIMITIVE_VARIANT		*p_variant);

/*****************************************************************************\
	\Public Function Bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS JOB_COMMON_SetXdataPropertyInfo (
                                        _in_ RCM_JOB        *p_job,
                                        _in_ JOB_PROP_INFO  *p_prop_info,
                                        _in_ XDATA          *p_data)
{
	XDEBUG_DEFINE_FUNC(JOB_COMMON_SetXdataPropertyInfo)

    XSTATUS         stat = X_OK;
    XUCHAR          *p_dest;
    int             prop_index = 0;
    JOB_PROP_DESC   *p_prop_desc = XNULL;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_prop_info);
	XDEBUG_ASSERT(p_data);

	p_prop_desc = &p_job->p_factory->props_table.table[p_prop_info->prop];

    /* check prop is in this job's range */
    XDEBUG_ASSERT(p_job->p_factory->props_table.table_size >p_prop_info->prop);

    /* if this is a distributed prop check the handle is valid */
    XDEBUG_ASSERT( (p_prop_desc->num_uses == SINGLE_PROP_USE) ||
                   (p_prop_desc->num_uses > p_prop_info->propItemHandle));

    /* check that prop is really of XDATA type */
    XDEBUG_ASSERT(p_prop_desc->prop_type == E_PROP_DATA_TYPE_XDATA);

    if(p_prop_desc->num_uses != SINGLE_PROP_USE)
	{
		prop_index = p_prop_info->propItemHandle;
	}

    p_dest = (XUCHAR*)(p_job->props_cache.p_memory +
		p_job->p_factory->props_table.table[p_prop_info->prop].cache_offset +
        (sizeof(XDATA)*prop_index));

	memcpy(p_dest, p_data, sizeof(XDATA));

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_COMMON_GetXdataPropertyInfo (
	_in_	RCM_JOB			*p_job,
	_in_	JOB_PROP_INFO	*p_prop_info,
	_out_	XDATA			*p_data)
{
	XDEBUG_DEFINE_FUNC(JOB_COMMON_GetXdataPropertyInfo)

	XSTATUS	stat = X_OK;
	XCHAR	*p_src;
	int		prop_index = 0;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_prop_info);
	XDEBUG_ASSERT(p_data);

	/* assertion that prop is in this job's range */
	XDEBUG_ASSERT(
		p_job->p_factory->props_table.table_size > p_prop_info->prop);
	/* assertion that if this is a distributed prop the handle is valid */
	XDEBUG_ASSERT((p_job->p_factory->props_table.table[p_prop_info->prop].
		num_uses == SINGLE_PROP_USE) ||
		(p_job->p_factory->props_table.table[p_prop_info->prop].
		num_uses > p_prop_info->propItemHandle));
	/* assertion that prop is really of XDATA type */
	XDEBUG_ASSERT(p_job->p_factory->props_table.table[p_prop_info->prop].
		prop_type == E_PROP_DATA_TYPE_XDATA);

	if(p_job->p_factory->props_table.table[p_prop_info->prop].
		num_uses != SINGLE_PROP_USE)
	{
		prop_index = p_prop_info->propItemHandle;
	}

    p_src = (XCHAR*)(p_job->props_cache.p_memory +
		p_job->p_factory->props_table.table[p_prop_info->prop].cache_offset +
        (sizeof(XDATA)*prop_index));

	memcpy(p_data, p_src, sizeof(XDATA));

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_COMMON_GetCachedProperty (
	_in_	RCM_JOB				*p_job,
	_in_	JOB_PROP_INFO		*p_prop_info,
	_out_	RCM_JOB_PROPERTY_VALUE	*p_prop_val)
{
    XSTATUS         stat = X_OK;
    JOB_PROP_DESC		*p_prop_desc = XNULL;
	int					copy_size = 0;
    XUCHAR              *p_dest = XNULL;
    XUCHAR              *p_src = XNULL;
	XLONG				prop_bit = 1;
    XDATA				xdata_val;

    XDEBUG_DEFINE_FUNC(JOB_COMMON_GetCachedProperty)

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_prop_info);
	XDEBUG_ASSERT(p_prop_val);

	if(p_prop_info->prop < 0 ||
		p_prop_info->prop >= p_job->p_factory->props_table.table_size)
	{
		XDEBUG_ASSERT_ZERO("illegal prop id");
		XERR_RAISE(stat, X_ERROR);
	}

    p_prop_desc = &p_job->p_factory->props_table.table[p_prop_info->prop];

	/* validating property is cached */
	if(p_prop_desc->cache_offset == ILLEGAL_CACHE_OFFSET)
	{
		XDEBUG_ASSERT_ZERO("not a cached property");
		XERR_RAISE(stat, X_ERROR);
	}

	/* validating the prop instance */
	if(p_prop_desc->num_uses > 1 &&
		p_prop_info->propItemHandle >= p_prop_desc->num_uses)
	{
		XDEBUG_ASSERT_ZERO("illegal distributed property handle");
		XERR_RAISE(stat, X_ERROR);
	}

	/* return value setting */
	p_prop_val->dataType = p_prop_desc->prop_type;

    if(p_prop_desc->prop_type == E_PROP_DATA_TYPE_BOOL)
	{
		prop_bit <<= p_prop_desc->cache_offset;
		/* if this is a distributed property shift the bit to the right
		position */
		if(p_prop_desc->num_uses > 1)
		{
			prop_bit <<= (p_prop_info->propItemHandle);
		}

		p_prop_val->value.boolVal = XFALSE;
		if( (p_job->props_cache.propBitSet) & prop_bit)
		{
			p_prop_val->value.boolVal = XTRUE;
		}
	}
	else
	{
		stat = JOB_COMMON_SizeOfType(p_prop_desc->prop_type, &copy_size);
		XERR_OK_AB(stat);

		/* double check for copy size */
		XDEBUG_ASSERT(copy_size > 0);

        p_src = (XUCHAR*)&p_job->props_cache.p_memory[p_prop_desc->cache_offset];
		/* in case of distributed property set src to relevant instance */
		if(p_prop_desc->num_uses > 1)
		{
			p_src += (copy_size * (p_prop_info->propItemHandle));
		}

        p_dest = (XUCHAR*)&p_prop_val->value.ucharVal;
		/* in case of XDATA the metadata is extracted in this step */
		if(p_prop_desc->prop_type == E_PROP_DATA_TYPE_XDATA)
		{
            p_dest = (XUCHAR *)&xdata_val;
		}

		memcpy(p_dest, p_src, copy_size);

		/* copy the XDATA value */
		if(p_prop_desc->prop_type == E_PROP_DATA_TYPE_XDATA)
		{
			/* ensure destination has enough memory for property */
			if(p_prop_val->value.dataVal.length < xdata_val.length)
			{
				XDEBUG_ASSERT_ZERO("not enough room for extraction");
				XERR_RAISE(stat, X_ERROR);
			}

            memcpy(p_prop_val->value.dataVal.data,
                   xdata_val.data,
                   xdata_val.length);
            p_prop_val->value.dataVal.length = xdata_val.length;
		}
	}

    XDEBUG_EXIT_POINT;

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_COMMON_SetCachedProperty (
	_in_	RCM_JOB				*p_job,
	_in_	JOB_PROP_INFO		*p_prop_info,
	_in_	RCM_JOB_PROPERTY_VALUE	*p_prop_val)
{
	XDEBUG_DEFINE_FUNC(JOB_COMMON_SetCachedProperty)

	XSTATUS				stat = X_OK;
	JOB_PROP_DESC		*p_prop_desc = XNULL;
	int					copy_size = 0;
    XUCHAR              *p_dest = XNULL;
    XUCHAR              *p_src = XNULL;
	XLONG				prop_bit = 1;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_prop_info);
	XDEBUG_ASSERT(p_prop_val);

	if(p_prop_info->prop < 0 ||
		p_prop_info->prop >= p_job->p_factory->props_table.table_size)
	{
		XDEBUG_ASSERT_ZERO("illegal prop id");
		XERR_RAISE(stat, X_ERROR);
	}

	p_prop_desc = &p_job->p_factory->props_table.table[p_prop_info->prop];

	/* validating property is cached */
	if(p_prop_desc->cache_offset == ILLEGAL_CACHE_OFFSET)
	{
		XDEBUG_ASSERT_ZERO("not a cached property");
		XERR_RAISE(stat, X_ERROR);
	}

	/* validating the prop instance */
	if(p_prop_desc->num_uses > 1 &&
		p_prop_info->propItemHandle >= p_prop_desc->num_uses)
	{
		XDEBUG_ASSERT_ZERO("illegal distributed property handle");
		XERR_RAISE(stat, X_ERROR);
	}

    switch (p_prop_desc->prop_type) {

        case E_PROP_DATA_TYPE_XDATA:
            stat = JOB_COMMON_SetXdataPropertyInfo(p_job, p_prop_info,
                                                   &p_prop_val->value.dataVal);
            XERR_OK_AB(stat);
            break;

        case E_PROP_DATA_TYPE_BOOL:
            /* boolean props are kept in a seperate bit cache memory */
            prop_bit <<= p_prop_desc->cache_offset;

            /* for distributed property shift the bit to the right position */
            if(p_prop_desc->num_uses > 1) {
                prop_bit <<= (p_prop_info->propItemHandle);
            }

            /* toggle off the bit */
            p_job->props_cache.propBitSet &= ~prop_bit;

            if(p_prop_val->value.boolVal == XTRUE) {
                /* if setting true value, toggle the bit on */
                p_job->props_cache.propBitSet |= prop_bit;
            }
            break;

        default:
            stat = JOB_COMMON_SizeOfType(p_prop_desc->prop_type, &copy_size);
            XERR_OK_AB(stat);

            /* double check for copy size */
            XDEBUG_ASSERT(copy_size > 0);

            p_dest = (XUCHAR*)&p_job->props_cache.p_memory[p_prop_desc->cache_offset];
            /* in case of distributed property set src to relevant instance */
            if(p_prop_desc->num_uses > 1)
            {
                p_dest += (copy_size * (p_prop_info->propItemHandle));
            }

            p_src = (XUCHAR*)&p_prop_val->value.charVal;
            memcpy(p_dest, p_src, copy_size);
            break;
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_COMMON_GetInfo (
	_in_    RCM_JOB			*p_job,
	_out_   RCM_JOB_INFO	*p_job_info)
{
	XDEBUG_DEFINE_FUNC(JOB_COMMON_GetInfo)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_job);
	XDEBUG_ASSERT(p_job_info);

    /* job type */
    p_job_info->job_type = p_job->p_factory->type;
    XDEBUG_HIGH_REPORT_1(0u, " type %d \n", p_job_info->job_type);

    /* job resources info */
	stat = JOB_GetCurrentAssignment(p_job, &p_job_info->assignment);
	XERR_AB(stat == X_OK);

	XDEBUG_EXIT_POINT;
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS JOB_COMMON_SizeOfType (
	_in_	RCM_JOB_PROP_DATA_TYPE	data_type,
	_out_	int					*p_size)
{
	XDEBUG_DEFINE_FUNC(JOB_COMMON_SizeOfType)

	XSTATUS	stat = X_OK;

	XDEBUG_ASSERT(p_size);

	switch (data_type) {

        case E_PROP_DATA_TYPE_ULONG:
			*p_size = sizeof(XULONG);
			break;
        case E_PROP_DATA_TYPE_LONG:
            *p_size = sizeof(XLONG);
			break;
        case E_PROP_DATA_TYPE_USHORT:
			*p_size = sizeof(XUSHORT);
			break;
        case E_PROP_DATA_TYPE_SHORT:
			*p_size = sizeof(XSHORT);
			break;
        case E_PROP_DATA_TYPE_UCHAR:
			*p_size = sizeof(XUCHAR);
			break;
        case E_PROP_DATA_TYPE_CHAR:
            *p_size = sizeof(XCHAR);
			break;
        case E_PROP_DATA_TYPE_BOOL:
			*p_size = sizeof(XBOOL);
			break;
        case E_PROP_DATA_TYPE_XDATA:
			*p_size = sizeof(XDATA);
			break;
		default:
			*p_size = -1;
			stat = X_ERROR;
	}

	return stat;
}


/*===========================================================================*/
PUBFUNC void JOB_COMMON_PrintPropertyValue (RCM_JOB_PROPERTY_VALUE *p_propValue)
{
#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
    XDEBUG_DEFINE_FUNC(PrintPropValue)

	switch (p_propValue->dataType) {

        case E_PROP_DATA_TYPE_ULONG:
            XDEBUG_HIGH_REPORT_1(0u, " %d \n", p_propValue->value.ulongVal);
			break;

        case E_PROP_DATA_TYPE_LONG:
            XDEBUG_HIGH_REPORT_1(0u, " %d \n", p_propValue->value.longVal);
			break;

        case E_PROP_DATA_TYPE_USHORT:
            XDEBUG_HIGH_REPORT_1(0u, " %d \n", p_propValue->value.ushortVal);
			break;

        case E_PROP_DATA_TYPE_SHORT:
            XDEBUG_HIGH_REPORT_1(0u, " %d \n", p_propValue->value.shortVal);
			break;

        case E_PROP_DATA_TYPE_UCHAR:
        case E_PROP_DATA_TYPE_CHAR:
            XDEBUG_HIGH_REPORT_1(0u, " %c \n", p_propValue->value.ucharVal);
			break;

        case E_PROP_DATA_TYPE_BOOL:
            XDEBUG_HIGH_REPORT_1(0u, " %s \n", (p_propValue->value.boolVal == XTRUE ? "TRUE" : "FALSE" ));
			break;

        case E_PROP_DATA_TYPE_XDATA:
			XDEBUG_HIGH_REPORT_1(0u, "memory address 0x%X, ", p_propValue->value.dataVal.data);
			break;

		default:
            XDEBUG_HIGH_REPORT_0(0u, "unknown type");
			break;
	}
#else
	{
		p_rcm_un_used_var= (char*)p_propValue;
	}

#endif

}
/*===========================================================================*/
PUBFUNC int JOB_COMMON_PropertyValuesComparator (
	_in_	RCM_JOB_PROPERTY_VALUE	*p_val_1,
	_in_	RCM_JOB_PROPERTY_VALUE	*p_val_2)
{
	XDEBUG_DEFINE_FUNC(JOB_COMMON_PropertyValuesComparator)

	XULONG val1;
	XULONG val2;

	PRIMITIVE_VARIANT variant1;
	PRIMITIVE_VARIANT variant2;

	val1 = PropValToLong(p_val_1, &variant1);
	val2 = PropValToLong(p_val_2, &variant2);

	if(variant1 != variant2)
	{
	    XDEBUG_WARNING_0(0u, "signed/unsigned mismatch in comparison");
	}

	if(variant1 == E_PRIMITIVE_SIGNED && variant2 == E_PRIMITIVE_SIGNED)
	{
		return (int) (  ((XLONG)val1)-((XLONG)val2)  );
	}
	return (int)(val1-val2);
}


PRVFUNC XULONG PropValToLong(
	_in_	RCM_JOB_PROPERTY_VALUE	*p_prop_val,
	_out_	PRIMITIVE_VARIANT		*p_variant)
{
	XDEBUG_DEFINE_FUNC(PrintPropValue)

	XULONG result;

	XDEBUG_ASSERT(p_prop_val);
	XDEBUG_ASSERT(p_variant);

	switch(p_prop_val->dataType)
	{
	case E_PROP_DATA_TYPE_ULONG:
		result = p_prop_val->value.ulongVal;
		*p_variant = E_PRIMITIVE_UN_SIGNED;
		break;
	case E_PROP_DATA_TYPE_LONG:
		result = (XULONG)p_prop_val->value.longVal;
		*p_variant = E_PRIMITIVE_SIGNED;
		break;
	case E_PROP_DATA_TYPE_USHORT:
		result = (XULONG)p_prop_val->value.ushortVal;
		*p_variant = E_PRIMITIVE_UN_SIGNED;
		break;
	case E_PROP_DATA_TYPE_SHORT:
		result = (XULONG)p_prop_val->value.shortVal;
		*p_variant = E_PRIMITIVE_SIGNED;
		break;
	case E_PROP_DATA_TYPE_CHAR:
		result = (XULONG)p_prop_val->value.charVal;
		*p_variant = E_PRIMITIVE_SIGNED;
		break;
	case E_PROP_DATA_TYPE_UCHAR:
		result = (XULONG)p_prop_val->value.ucharVal;
		*p_variant = E_PRIMITIVE_UN_SIGNED;
		break;
	case E_PROP_DATA_TYPE_BOOL:
		result = 0;
		if(p_prop_val->value.boolVal)
		{
			result = 1;
		}
		*p_variant = E_PRIMITIVE_UN_SIGNED;
		break;
	default:
		result = 0;
		*p_variant = E_PRIMITIVE_SIGNED;
	}

	return result;
}
