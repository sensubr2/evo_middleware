
typedef XUSHORT TD_MJD;
typedef XUSHORT TD_FLAGS;

#define TD_UNKNOWN_VALIDITY	(TD_FLAGS)1

/******************************************************************** 
/ Only middlewares that don't provide millisecond accuracy of clocks  
/ should provide a clock ticks function instead using the following
/********************************************************************/ 
typedef struct _ticks_info_t {
	XSTATUS		(*CORE_GET_TICKS)(XULONG *ticks);	/* function to get ticks*/
	XULONG		ticks_per_second;					/* number of ticks every second*/
	XULONG		ticks_wrap_around;					/* max ticks before restarts at 0*/
} TD_TICKS_INFO_T;


/******************************************************************** 
// The middleware need only provide one of the get_current time 
// functions (i.e. first 3 functions below). They are listed in
// order of preference.
//********************************************************************/ 
typedef struct _t_date_port_t {
	XSTATUS		(*CORE_GET_CURRENT_DATE_ANSI)(TDATE_TIME *ansi);
	XSTATUS		(*CORE_GET_CURRENT_DATE_MODIFIED_JULIAN)(TD_MJD *mjd, XLONG secs);
	XSTATUS		(*CORE_GET_CURRENT_DATE_GREGORIAN)(TDATE_GREGORIAN *date);
	XSTATUS		(*CORE_GET_LOCAL_OFFSET)(XLONG *offset);
	TD_TICKS_INFO_T		*ticks_info;
	TD_FLAGS			flags;
} TDATE_PORT_T;

extern TDATE_PORT_T TDatePort;


