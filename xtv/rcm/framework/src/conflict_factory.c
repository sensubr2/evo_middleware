/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y         C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This class implements the calls to the
  conflict factory callbacks.

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "conflict_factory.h"
#include "conflict_private.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("conflict_factory.c",RCM)


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Private Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC CONFLICT* CF_CreateConflict (
	_in_	CONFLICT_FACTORY			*p_conf_factory,
	_in_	CONFLICT_CONSTRUCTION_INFO	*p_construction_info);
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CF_DestroyConflict(
	_in_ CONFLICT_FACTORY	*p_conf_factory,
	_in_ CONFLICT			*p_conflict);
/*===========================================================================*/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CF_GetConflict (
		_in_		CONFLICT_FACTORY			*p_conf_factory,
	_in_	CONFLICT_INFO		*p_info,
		_in_		XCLIENT_ID					client,
	_out_	XRCM_CONFLICT_HANDLE	*p_conflict_handle)
{
	XDEBUG_DEFINE_FUNC(CF_GetConflict)

    XSTATUS stat = X_OK;
	CONFLICT	*p_conflict = XNULL;
	/* creation info if new conflict is required */
	CONFLICT_CONSTRUCTION_INFO	creation_info;

	XDEBUG_ASSERT(p_conf_factory != XNULL);
	XDEBUG_ASSERT(p_info != XNULL);
	/*XDEBUG_ASSERT(client != XCLIENT_ILLEGAL_ID);*/
	XDEBUG_ASSERT(p_conflict_handle);

	/* return value init */
	*p_conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;

	/* creating construction info */
	creation_info.construction_type =
		E_CONFLICT_CONSTRUCTION_INFO_TYPE_EXTERNAL;
	creation_info.construction_info.external_info.client = client;
	creation_info.construction_info.external_info.p_info = p_info;

	p_conflict = CF_CreateConflict(p_conf_factory, &creation_info);

	if(p_conflict)
	{
		stat = CONFLICT_GetExternalHandle(p_conflict, p_conflict_handle);
		XERR_AB(stat == X_OK);

		XDEBUG_ASSERT(*p_conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL);
	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		*p_conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CF_Notify(
	_in_ CONFLICT_FACTORY		*p_conf_factory,
	_in_ EXTENDED_CONFLICT_INFO	*p_info)
{
	XDEBUG_DEFINE_FUNC(CF_Notify)

	XSTATUS		stat = X_OK;
	CONFLICT	*p_conflict = XNULL;
	/* variables for open conflicts iteration */
	AL_ITERATOR			*p_itr = XNULL;
	ARRAY_LIST_HANDLE	conf_handle;
	/* flag for yes/no questions */
	XBOOL	bool_flag;
	/* conflict construction info */
	CONFLICT_CONSTRUCTION_INFO	conf_info;

	XDEBUG_ASSERT(p_conf_factory);
	XDEBUG_ASSERT(p_conf_factory->is_new_conf_required);

	/* check all open conflicts if still open */
	stat = AL_GetIterator(p_conf_factory->p_conflicts_al, &p_itr);
	XERR_AB(stat == X_OK && p_itr);

	do{
		p_conflict = XNULL;

		/* get next handle from iterator */
		stat = AL_Iterator_GetNext(p_itr, &conf_handle);
		XERR_OK_AB(stat);

		/* process only if valid handle */
		if(conf_handle != AL_ILLEGAL_HANDLE)
		{
			/* get conflict object */
			stat = AL_GET_ELEM(
				p_conf_factory->p_conflicts_al, conf_handle, &p_conflict);
			XERR_AB(stat == X_OK && p_conflict);

			/* check if still open */
			stat = CONFLICT_IsOpen(p_conflict, &bool_flag);
			XERR_OK_AB(stat);

			if(!bool_flag)
			{
				/* if conflict is closed destroy it */
				stat = CF_DestroyConflict(p_conf_factory, p_conflict);
				XERR_OK_AB(stat);
			}
		}
	}while(conf_handle != AL_ILLEGAL_HANDLE);

	/* create new conflict if required */
	stat = p_conf_factory->is_new_conf_required(
		p_conf_factory, p_info, &bool_flag);
	XERR_OK_AB(stat);

	/* if new conflict is required */
	if(bool_flag)
	{
		conf_info.construction_type = E_CONFLICT_CONSTRUCTION_INFO_TYPE_INTERNAL;
		conf_info.construction_info.p_internal_info = p_info;

		/* it makes no difference if a conflict is created or not, so
		return value is not checked */
		CF_CreateConflict(p_conf_factory, &conf_info);
	}

	XDEBUG_EXIT_POINT;

	if(p_itr)
	{
		stat = AL_CloseIterator(p_itr);
		XDEBUG_ASSERT(stat == X_OK);
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CF_ConflictUnregistered(
	_in_ CONFLICT_FACTORY	*p_conf_factory,
	_in_ CONFLICT			*p_conflict)
{
	XDEBUG_DEFINE_FUNC(CF_ConflictUnregistered)

	XSTATUS				stat = X_OK;
	XBOOL				is_open;
	CONFLICT_FACTORY	*p_validation_factory = XNULL;

	XDEBUG_ASSERT(p_conf_factory);
	XDEBUG_ASSERT(p_conflict);

	/* ensure this is the conflict's factory */
	stat = CONFLICT_GetFactory(p_conflict, &p_validation_factory);
	XERR_AB(p_validation_factory && stat == X_OK);

	if(p_validation_factory != p_conf_factory)
	{
		XDEBUG_ASSERT_ZERO("not this factory's conflict");
		XERR_RAISE(stat, X_ERROR);
	}

	stat = CONFLICT_IsOpen(p_conflict, &is_open);
	XERR_OK_AB(stat);

	if(!is_open)
	{
		stat = CF_DestroyConflict(p_conf_factory, p_conflict);
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;

	return stat;
}

/*****************************************************************************\
	\Private Functions Bodies
\*****************************************************************************/

/*===========================================================================*/
PRVFUNC CONFLICT* CF_CreateConflict (
	_in_	CONFLICT_FACTORY			*p_conf_factory,
	_in_	CONFLICT_CONSTRUCTION_INFO	*p_construction_info)
/*!<
	\Description: Returns a new conflict if not error and new conflict is
	opened.
	\Parameters:
		\- p_conf_factory :
		\- p_construction_info :
	\Returns: a valid conflict's address or XNULL.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(CF_CreateConflict)

	XSTATUS				stat = X_OK;
	CONFLICT			*p_conflict = XNULL;
	XBOOL				is_open;
	ARRAY_LIST_HANDLE	conf_handle = AL_ILLEGAL_HANDLE;

	XDEBUG_ASSERT(p_conf_factory);
	XDEBUG_ASSERT(p_construction_info);

	/* allocate memory for new conflict */
	stat = AL_AddElem(p_conf_factory->p_conflicts_al, XNULL, &conf_handle);
	XERR_AB(stat == X_OK && conf_handle != AL_ILLEGAL_HANDLE);

	stat = AL_GET_ELEM(
		p_conf_factory->p_conflicts_al, conf_handle, &p_conflict);
	XERR_AB(stat == X_OK && p_conflict);

	/* init of conflict's factory fields in conflict */
	p_conflict->internal_handle = conf_handle;
	p_conflict->p_factory = p_conf_factory;
	p_conflict->p_virtual_table = &p_conf_factory->conflict_vt;

	/* call the conflict's constructor */
	stat = CONFLICT_Construct(p_conflict, p_construction_info);
	XERR_OK_AB(stat);

	stat = CONFLICT_IsOpen(p_conflict, &is_open);
	XERR_OK_AB(stat);

	if(!is_open)
	{
		stat = CF_DestroyConflict(p_conf_factory, p_conflict);
		XERR_OK_AB(stat);

		p_conflict = XNULL;
	}
	else
	{
		/* if the conflict is here to stay, register it in CM */
		stat = CONFLICT_RegisterInCM(p_conflict);
		XERR_OK_AB(stat);

	}

	XDEBUG_EXIT_POINT;

	if(stat != X_OK)
	{
		if(conf_handle != AL_ILLEGAL_HANDLE)
		{
			stat = AL_RemoveElem(p_conf_factory->p_conflicts_al, conf_handle);
			XDEBUG_ASSERT(stat == X_OK);
		}

		p_conflict = XNULL;
	}

	return p_conflict;
}

/*===========================================================================*/
PUBFUNC XSTATUS CF_DestroyConflict(
	_in_ CONFLICT_FACTORY	*p_conf_factory,
	_in_ CONFLICT			*p_conflict)
/*!<
	\Description: Calls the conflict's destructor and deletes the conflict
	object.
	\Parameters:
		\- p_conf_factory :
		\- p_construction_info :
	\Returns: a valid conflict's address or XNULL.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(CF_DestroyConflict)

	XSTATUS	stat = X_OK;

	XDEBUG_LOW_REPORT_1(0u, "Conflict 0x%x is destroyed",p_conflict->external_handle);

	stat = CONFLICT_UnRegisterFromCM(p_conflict);
	XERR_OK_AB(stat);

	stat = CONFLICT_Destruct(p_conflict);
	XERR_OK_AB(stat);

	stat = AL_RemoveElem(
		p_conf_factory->p_conflicts_al, p_conflict->internal_handle);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	return stat;
}
