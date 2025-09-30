#ifndef _OIPFPEER_SYSTEMENV_H_
#define _OIPFPEER_SYSTEMENV_H_

#ifdef __cplusplus
extern "C"
{
#endif

/*!
\addtogroup oipfConfiguration
@{
*/

/*! \brief Retrieves locale information from the platform.

Called when asking the platform for locale information such as the preferred audio language, preferred subtitle language and country id.
(cmp. 7.3.2 [OIPF]). The TOIPFLocaleInfo struct is allocated on the browser side and passed to the platform to be filled with OIPFStrings, 
allocated by \ref OIPF_AllocateString. Allocated memory is then handled by the browser.

If no preferred language is set, netfront internally uses an empty string for the language list (compare: OIPF specs chapter 7.3.2.1).

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - oipfConfiguration in this case
\param out_localeInfo out value data structure containing the requested locale information
*/
void OIPFConfiguration_GetLocaleInfoPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, TOIPFLocaleInfo *out_localeInfo);


/*!
@}
*/
/*!
	get the space (in megabytes) available on the storage device for recordings.
	\param -
	\return Amount of free space on the storage device.
*/
slim_int HbbTVDiscInfo_GetFreePeer(void);

/*!
	get the total capacity (in megabytes) of the storage device.
	\param -
	\return Total capacity of the storage device.
*/
slim_int HbbTVDiscInfo_GetTotalPeer(void);

/*!
	get the space (in megabytes) reserved for scheduled or ongoing recordings and downloads.
	\param -
	\return Amount of reserved space on the storage device.
*/
slim_int HbbTVDiscInfo_GetReservedPeer(void);

/*!
	By using this method the application is able to determine, how much memory
	is available at the platform. 

	Based on this the application may handle it's cache strategy.
	\param -
	\return The amount of memory which is available to the application, 
		or -1 if the amount of free memory can not be determined
*/
slim_int HbbTVApplicationPrivateData_GetFreeMemPeer(void);


#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif /* _OIPFPEER_SYSTEMENV_H_ */
