/*
	dvb.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_DVB_CHANNEL_H_PRIVATE
#define SLIM_DVB_CHANNEL_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_DVB_SCHEME


/*              */
/* dvb: stream */
/*              */

#ifndef SLIM_DVB_DEFREADCHUNK
/* default buffer size for one chunk reading from a DVB Stream */
#define SLIM_DVB_DEFREADCHUNK 32767
#endif

#ifndef SLIM_DVB_MAX_OPENS
/* maximum number of DVB streams allowed to be opened simultaneously */
#define SLIM_DVB_MAX_OPENS 5
#endif

#ifndef SLIM_DVB_SLEEP_TIME
/* default sleep duration (in ms) for the browser when the DVBReadPeer returns IOSLEEP */
#define SLIM_DVB_SLEEP_TIME 200
#endif


enum {
	SLIM_DVB_STATE_NEEDSTREAM,
	SLIM_DVB_STATE_NEEDCONTENT,
	SLIM_DVB_STATE_NEEDCLOSE,
	SLIM_DVB_STATE_DONE,
	SLIM_DVB_STATES
};


#define TDVBChannel_Lock(self) ((iTDVBChannel *)slim_handle_lock((slim_handle)(self)))
#define TDVBChannel_Unlock(self) (slim_handle_unlock((slim_handle)(self)))
#define TDVBChannel_Locate(self) ((iTDVBChannel *)slim_handle_locate((slim_handle)(self)))
#define TDVBChannel_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))

/* protected member */

#endif /*SLIM_CONFIG_USE_DVB_SCHEME*/

SLIM_END_C_LINKAGE

#endif /*SLIM_DVB_CHANNEL_H_PRIVATE*/
/*
	dvb.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_DVB_CHANNEL_H_PRIVATE
#define SLIM_DVB_CHANNEL_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_DVB_SCHEME


/*              */
/* dvb: stream */
/*              */

#ifndef SLIM_DVB_DEFREADCHUNK
/* default buffer size for one chunk reading from a DVB Stream */
#define SLIM_DVB_DEFREADCHUNK 32767
#endif

#ifndef SLIM_DVB_MAX_OPENS
/* maximum number of DVB streams allowed to be opened simultaneously */
#define SLIM_DVB_MAX_OPENS 5
#endif

#ifndef SLIM_DVB_SLEEP_TIME
/* default sleep duration (in ms) for the browser when the DVBReadPeer returns IOSLEEP */
#define SLIM_DVB_SLEEP_TIME 200
#endif


enum {
	SLIM_DVB_STATE_NEEDSTREAM,
	SLIM_DVB_STATE_NEEDCONTENT,
	SLIM_DVB_STATE_NEEDCLOSE,
	SLIM_DVB_STATE_DONE,
	SLIM_DVB_STATES
};


#define TDVBChannel_Lock(self) ((iTDVBChannel *)slim_handle_lock((slim_handle)(self)))
#define TDVBChannel_Unlock(self) (slim_handle_unlock((slim_handle)(self)))
#define TDVBChannel_Locate(self) ((iTDVBChannel *)slim_handle_locate((slim_handle)(self)))
#define TDVBChannel_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))

/* protected member */

#endif /*SLIM_CONFIG_USE_DVB_SCHEME*/

SLIM_END_C_LINKAGE

#endif /*SLIM_DVB_CHANNEL_H_PRIVATE*/
