#we will need XTVSER_FEATURE_NON_TS_PLAYBACK only when some other component apart from MS wants to use the define
#till then directly enable the MS define
XTV_MAKE_ARGS += ENABLE_PLAY_FROM_NON_TS=true 

