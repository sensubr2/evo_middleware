#ifndef DBPOWER_H
#define DBPOWER_H

/* for testing with stubs #define NO_POWER_SAVE */

#ifdef NO_POWER_SAVE

#define DBPOWER_Init()	X_OK
#define DBPOWER_Term()	X_OK
#define _DBPOWER_SetNeed(x, y)
#define DBPOWER_ON(x)
#define DBPOWER_RESTORE(x)

#define DbPowerIsPowerOn(x)	XTRUE
#define DBPOWER_Get_last_device_power_state(x, y)
#define	DBPOWER_Set_last_device_power_state(x, y)

#else /*not NO_POWER_SAVE*/

XSTATUS DBPOWER_Init(void);
XSTATUS DBPOWER_Term(void);

void	_DBPOWER_SetNeed(int increment, XDB_DEVICE_TYPE device_type);
XBOOL   DbPowerIsPowerOn(XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle);
void	DBPOWER_Get_last_device_power_state(XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle, XBOOL *pow_state);
void	DBPOWER_Set_last_device_power_state(XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle, XBOOL pow_state);


#define POWER_CONTROL
#ifndef POWER_CONTROL

#define DBPOWER_ON(x)
#define DBPOWER_RESTORE(x)

#else

#define DBPOWER_ON(x)      _DBPOWER_SetNeed(1, x);
#define DBPOWER_RESTORE(x) _DBPOWER_SetNeed(-1, x);

#endif

#endif /*not NO_POWER_SAVE*/


#endif /*DBPOWER_H*/
