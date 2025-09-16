#include "xdebug_ng.h"
#include "rcm_if.h"

XDEBUG_DEFINE_FILE("rcm_if_pip.c", RCM)

XSTATUS RCM_DEST_LOCATOR_Copy(_out_ RCM_DEST_LOCATOR*       pDest_locator,
                              _in_ const RCM_DEST_LOCATOR*  pSource_locator)
{
   XDEBUG_DEFINE_FUNC(RCM_DEST_LOCATOR_Copy)

   XSTATUS  stat = X_OK;

   stat = XMW_LOCATOR_CONTEXT_Copy(&pDest_locator->context, &pSource_locator->context);

   XERR_OK_AB(stat);
   XDEBUG_EXIT_POINT;
   
   return stat;
}

XSTATUS RCM_DEST_LOCATOR_MakeFromXLoc(_in_ const XLOCATOR*       pXloc,
                                      _out_ RCM_DEST_LOCATOR*    pDest)
{
   XDEBUG_DEFINE_FUNC(RCM_DEST_LOCATOR_MakeFromXLoc)

   XSTATUS   stat = X_OK;

   stat = XMW_LOCATOR_CONTEXT_MakeFromLocator(pXloc, &pDest->context);

   XERR_OK_AB(stat);
   XDEBUG_EXIT_POINT;
   return stat;

}

XSTATUS RCM_DEST_LOCATOR_MakeFromDestId(_in_ const XULONG destination_id,
                                        _out_ XLOCATOR*   pDest_locator)
{
   XDEBUG_DEFINE_FUNC(RCM_DEST_LOCATOR_MakeFromDestId)

   XSTATUS stat = X_OK;

   stat = XMW_LOCATOR_CONTEXT_Make(destination_id, (XLOCATOR_CONTEXT *)pDest_locator);
   XERR_OK_AB(stat);
   XDEBUG_EXIT_POINT;
   return stat;

}

XSTATUS RCM_DEST_LOCATOR_MakeFromDestLocator(_in_ const RCM_DEST_LOCATOR*  pDest,
                                             _out_ XLOCATOR*               pXloc)
{
   XDEBUG_DEFINE_FUNC(RCM_DEST_LOCATOR_MakeFromDestLocator)

   XSTATUS  stat = X_OK;

   stat = XMW_LOCATOR_MakeFromLocatorContext(&pDest->context, pXloc);
   XERR_OK_AB(stat);
   XDEBUG_EXIT_POINT;
   return stat;

}

XSTATUS RCM_DEST_LOCATOR_ReadDestination(_in_ const XLOCATOR*    destination_locator,
                                         _out_ XULONG*           pDest_id)
{
   XDEBUG_DEFINE_FUNC(RCM_DEST_LOCATOR_ReadDestination)

   XSTATUS   stat = X_OK;

   stat = XMW_LOCATOR_ReadContext(destination_locator, pDest_id);
   XERR_OK_AB(stat);
   XDEBUG_EXIT_POINT;
   return stat;

}

