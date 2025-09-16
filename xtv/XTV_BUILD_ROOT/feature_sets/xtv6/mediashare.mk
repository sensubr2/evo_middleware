#we will need XTVSER_FEATURE_MEDIASHARE only when some other component apart from MS wants to use the define
#till then directly enable the MS define
XTV_MAKE_ARGS += MS_ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK=true 

