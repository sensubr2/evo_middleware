/*
Copyright (c) NDS Limited 2007

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*
*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/

#ifndef _PAN_ERR_H_
#define _PAN_ERR_H_

#ifndef UNUSED
#define UNUSED(x) ((x)=(x))
#endif

#ifndef UNUSED_ON_RELEASE
#define UNUSED_ON_RELEASE(x) ((x)=(x))
#endif

#ifndef UNUSED_ON_RELEASE_CONST
#define UNUSED_ON_RELEASE_CONST(x,y) do{ \
	if(x){UNUSED_ON_RELEASE(y);} \
	}while(0)
#endif

#ifndef UNCONST_ARG_OF_CB
#define UNCONST_ARG_OF_CB(x) ((x)=(x))
#endif

/*****************************************************************************\
Control flow macros
\*****************************************************************************/
/* The following macros should be used with the label E_EXIT
   The macros enable jumping to this label when an error occurs

Example usage:

func0(){
	...

	stat = func1(); E(stat); -->> if stat is not ok goto exit point
	stat = func2(); E_AB(stat); -->> if stat is not ok abort and goto exit point
	E(stat = func3()); -->> if stat is not ok goto exit point
	p1 = func4(); E_CND(p!=NULL);  -->> if p==null goto exit point
	p2 = func5(); E_AB_CND(p!=NULL);  -->> if p==null abort and goto exit point
	p3 = func6(); E_SET(p!=NULL, stat, PAN_STATUS_FAILURE); -->> if p==null put error status to stat and goto exit point
	p4 = func7(); E_AB_SET(p!=NULL, stat, PAN_STATUS_FAILURE); -->> if p==null put error status to stat, abort and goto exit point
	stat = func8();
	if (!IS_OK(stat)){
		a = 5;
		b = 7;
		c = 2;
		stat = PAN_STATUS_FAILURE;
		E_GO_ERR; -->> print an error msg to the log and goto exit point
	}
	...

E_EXIT:
	if (!IS_OK(stat)){
		do cleanup
		...
	}
	return stat;
}
*/

/* shorter macro for SYSTEM_STATUS_IS_OK, ... */
#define IS_OK(stat) SYSTEM_STATUS_IS_OK(stat)
#define IS_WARN(stat) (SYSTEM_STATUS_GET_SEVERITY(stat)==SEVERITY_WARNING)
#define IS_ERR(stat) (SYSTEM_STATUS_GET_SEVERITY(stat)>SEVERITY_WARNING)

/* goto the function exit point */
#define E_GO do {/*lint --e(801) */ goto E_EXIT;} while(0)

/* print an error msg to the log and goto the function exit point */
#define E_GO_ERR(msg) do {PANOS_LOG_ERROR("PAN ERR in " __FILE__ ":%d: %s",__LINE__, (msg)); E_GO;} while(0)
#define E_GO_INFO(msg) do {PANOS_LOG_INFO("PAN GOTO in " __FILE__ ":%d: %s",__LINE__, (msg)); E_GO;} while(0)
#define E_GO_WARN(msg) do {PANOS_LOG_WARN("PAN WARN in " __FILE__ ":%d: %s",__LINE__, (msg)); E_GO;} while (0)

/* check the condition expression, if its false goto the function exit point */
#define E_CND(cond) do {if (!(cond)) {E_GO_ERR(#cond);} } while(0)
#define E_CND_INFO(cond) do {if (!(cond)) {E_GO_INFO(#cond);} } while(0)
#define E_GO_IF(cond, msg) do {if (cond) {E_GO_ERR(msg);} } while(0)

/* check the status, if it is not ok goto the function exit point */

#define E(stat) do { \
	if (!IS_OK(stat)) { \
		if (IS_WARN(stat)){E_GO_WARN("IS_WARN(" #stat ")");} else {E_GO_ERR("IS_OK(" #stat ")");} \
	} \
} while(0)


/* check the condition expression, if its false, abort and goto the function exit point */
#define E_AB_CND(cond) do {PANOS_LOG_ASSERT(cond); E_CND(cond);} while(0)
/* check the status, if it is not ok, abort and goto the function exit point */
#define E_AB(stat) do {PANOS_LOG_ASSERT(!IS_ERR(stat)); E(stat);} while(0)

/* check the condition expression, if its false, set 'value' into 'var' and goto the function exit point */
#define E_SET(cond, var, value) do {if (!(cond)) {(var)=(value); E_GO_ERR(#cond);}} while(0)
#define E_SET_INFO(cond, var, value) do {if (!(cond)) {(var)=(value); E_GO_INFO(#cond);}} while(0)
#define E_SET_WARN(cond, var, value) do {if (!(cond)) {(var)=(value); E_GO_WARN(#cond);}} while(0)

/* check the condition expression, if its false, set 'value' into 'var', abort and goto the function exit point */
#define E_AB_SET(cond, var, value) do {PANOS_LOG_ASSERT(cond); E_SET((cond), (var), (value));} while(0)

/* ----- Advanced macros ----- */

#define EA_LOG_IF_ERR(status, fmtAndArgs) \
	do { \
	switch (SYSTEM_STATUS_GET_SEVERITY((status))) \
{ \
	case SEVERITY_WARNING: PANOS_LOG_WARN(fmtAndArgs); break; \
	case SEVERITY_SEVERE: PANOS_LOG_ERROR(fmtAndArgs); break; \
	case SEVERITY_FATAL: PANOS_LOG_FATAL(fmtAndArgs); break; \
	default: break; \
} \
	} while(0)

/* warn about stat, without goto */
#define E_WARN_STAT(stat) do{ \
	if (!IS_OK(stat)){ \
		PANOS_LOG_WARN("PAN_DIAG_WARN_STAT stat=%d",(stat)); \
	}}while(0)

/* warn about stat, without goto */
#define E_WARN_STAT_FUNC(stat,func) do{ \
	if (!IS_OK(stat)){ \
		PANOS_LOG_ERROR("%s failed: stat=0x%x", #func, (stat)); \
	}}while(0)

#endif /* _PAN_ERR_H_ */

