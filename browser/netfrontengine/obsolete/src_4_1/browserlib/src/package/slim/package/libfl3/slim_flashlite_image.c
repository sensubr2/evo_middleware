/*
	slim_flashlite_image.c
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/libwww.h>
#include <slim/package/fl3/flapi.h>
#include <slim/package/fl3/slimfl.h>

#ifdef SLIM_CONFIG_USE_FLASHLITE
#ifdef SLIM_FLASHLITE_CONFIG_USE_NETFRONT_IMAGE_DECODER

SLIM_API short
TFlashLitePlugin_SIGetImageInfo(struct MM_Object* pMMObj,
								unsigned long pImageId,
								const struct FI_ImageData* pImageData)
{
	NPP				instance;
	TBrowser		*browser;
	slim_int		mime;
	void			*decoder_class = slim_nil;

	TFlashLiteImageRequest	request;
	TSpecList				*list;
	slim_pix				pix;

	instance = TFlashLitePlugin_GetInstance(pMMObj);
	if (!instance) {
		return 0;
	}

	browser = APA_Browser(instance);
	mime = MIMEInfo_GuessBinary((slim_byte *)(pImageData->imageData), (slim_int)(pImageData->imageDataLength));
	
	switch (mime) {
#ifdef SLIM_CONFIG_USE_GIF
		case SLIM_MIME_IMAGE_GIF:
			decoder_class = (void *)&browser->fGIFDecoderClass;
			break;
#endif
#ifdef SLIM_CONFIG_USE_JPEG
		case SLIM_MIME_IMAGE_JPEG:
			decoder_class = (void *)&browser->fIJGJPEGDecoderClass;
			break;
#endif
#ifdef SLIM_CONFIG_USE_PNG
		case SLIM_MIME_IMAGE_PNG:
			decoder_class = (void *)&browser->fLIBPNGDecoderClass;
			break;
#endif
#ifdef SLIM_CONFIG_USE_BMP
		case SLIM_MIME_IMAGE_BMP:
			decoder_class = (void *)&browser->fBMPDecoderClass;
			break;
#endif
		default:
			return 0;
	}
	
	request.fStatus = IMAGE_REQUEST_STATUS_READY;
	request.fImageId = pImageId;
	request.fDecoderClass = decoder_class;
	request.fImageData.imageData = pImageData->imageData;
	request.fImageData.imageDataLength = pImageData->imageDataLength;
	request.fPlayerID = NPP_PlayerID(instance);
	
	list = NPP_ImageList(instance);
	pix = TSpecList_Append(list, &request);
	if (pix == slim_pix_nil) {
		return 0;
	}
	return 1;
}

static slim_bool
FlashLite_ConvertImage(TWWWImage image, struct FI_DecodeImageInfo *info)
{
	iTWWWImage		*i_image;
	TWWWPixelMap	*pixmap;
	void			*pixel;
	slim_int		pixmap_format, pixmap_type, x, y;
	slim_byte		*src, *dst;
	slim_word		p, c;
	
	switch (info->requestedFormat) {
		case FI_ImageFormat_RGB_444:
			pixmap_format = SLIM_WWWPIXMAP_RGB12;
			break;
		case FI_ImageFormat_RGB_555:
			pixmap_format = SLIM_WWWPIXMAP_ARGB16;
			break;
		case FI_ImageFormat_RGB_565:
			pixmap_format = SLIM_WWWPIXMAP_RGB16;
			break;
		case FI_ImageFormat_ARGB_8888:
			pixmap_format = SLIM_WWWPIXMAP_ARGB32;
			break;
		default:
			return slim_false;
	}

	i_image = TWWWImage_Lock(image);
	pixmap = TWWWImage_LockPixelMap(image, 0);	/* if in_frame > 0, not supported */
	pixmap_type = pixmap->fPixelMapType;

	if (pixmap_type != pixmap_format && 
		!(pixmap_type == SLIM_WWWPIXMAP_RGB32 && pixmap_format == SLIM_WWWPIXMAP_ARGB32) &&
		!(pixmap_type == SLIM_WWWPIXMAP_RGB16 && pixmap_format == SLIM_WWWPIXMAP_ARGB32) &&
		!(pixmap_type == SLIM_WWWPIXMAP_RGB16 && pixmap_format == SLIM_WWWPIXMAP_ARGB16)) {
		if (!TWWWPixelMap_Optimize(pixmap, pixmap_format)) {
			TWWWImage_UnlockPixelMap(image, 0);
			TWWWImage_Unlock(image);
			return slim_false;
		}
	}

	if (pixmap_type == SLIM_WWWPIXMAP_RGB16 && pixmap_format == SLIM_WWWPIXMAP_ARGB32) {
		pixel = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);
		for (y=0; y<(i_image->fHeight); y++) {
			src = (slim_byte *)pixel + pixmap->fRowBytes * y;
			dst = (slim_byte *)info->imageBuffer + info->scanlineBytes * y;
			for (x=0; x<(i_image->fWidth); x++) {
				p = (slim_word)*((slim_half *)src);
				c = ((p & 0xF800) << 8) + ((p & 0x07E0) << 5) + ((p & 0x1F) << 3);
#ifdef SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT
				*((unsigned int *)dst) = c | 0xFF000000;
#endif
#ifdef SLIM_CONFIG_COLOR_ALPHA_OPAQUE
				*((unsigned int *)dst) = c;
#endif
				src += sizeof(unsigned short);
				dst += sizeof(unsigned int);
			}
		}
		TWWWPixelMap_UnlockPixel(pixmap);
	} else if (pixmap_type == SLIM_WWWPIXMAP_RGB16 && pixmap_format == SLIM_WWWPIXMAP_ARGB16) {
		pixel = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);
		for (y=0; y<(i_image->fHeight); y++) {
			src = (slim_byte *)pixel + pixmap->fRowBytes * y;
			dst = (slim_byte *)info->imageBuffer + info->scanlineBytes * y;
			for (x=0; x<(i_image->fWidth); x++) {
				p = (slim_word)*((slim_half *)src);
				c = ((p & 0xF800) >> 1) + ((p & 0x07C0) >> 1) + ((p & 0x1F));
#ifdef SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT
				*((unsigned short *)dst) = (unsigned short)(c | 0x8000);
#endif
#ifdef SLIM_CONFIG_COLOR_ALPHA_OPAQUE
				*((unsigned short *)dst) = (unsigned short)c;
#endif
				src += sizeof(unsigned short);
				dst += sizeof(unsigned short);
			}
		}
		TWWWPixelMap_UnlockPixel(pixmap);
	} else {
		switch (pixmap_format) {
		case SLIM_WWWPIXMAP_RGB12:
		case SLIM_WWWPIXMAP_ARGB16:
		case SLIM_WWWPIXMAP_RGB16:
			pixel = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);
			for (y=0; y<(i_image->fHeight); y++) {
				src = (slim_byte *)pixel + pixmap->fRowBytes * y;
				dst = (slim_byte *)info->imageBuffer + info->scanlineBytes * y;
				for (x=0; x<(i_image->fWidth); x++) {
					*((unsigned short *)dst) = *((unsigned short *)src);
					src += sizeof(unsigned short);
					dst += sizeof(unsigned short);
				}
			}
			TWWWPixelMap_UnlockPixel(pixmap);
			break;
		case SLIM_WWWPIXMAP_ARGB32:
			pixel = TWWWPixelMap_LockPixel(pixmap, slim_nil, slim_nil);
			for (y=0; y<(i_image->fHeight); y++) {
				src = (slim_byte *)pixel + pixmap->fRowBytes * y;
				dst = (slim_byte *)info->imageBuffer + info->scanlineBytes * y;
				for (x=0; x<(i_image->fWidth); x++) {

	#ifdef SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT
					*((unsigned int *)dst) = *((unsigned int *)src) & 0x00FFFFFF |
											0xFF000000 - (*((unsigned int *)src) & 0xFF000000);
	#endif
	#ifdef SLIM_CONFIG_COLOR_ALPHA_OPAQUE
					*((unsigned int *)dst) = *((unsigned int *)src);
	#endif
					src += sizeof(unsigned int);
					dst += sizeof(unsigned int);
				}
			}
			TWWWPixelMap_UnlockPixel(pixmap);
			break; 
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}

	TWWWImage_UnlockPixelMap(image, 0);
	TWWWImage_Unlock(image);
	return slim_true;
}

void
FlashLite_DecodeImageProgress(NPP instance)
{
	TFlashLitePData*	pdata;
	TSpecList	*list;
	slim_pix	pix;
	slim_int	w, h;
	slim_int	poll;
	TFlashLiteImageRequest *request;
	TBrowser	*browser;
	TImageDecoder	decoder = slim_nil;
	TWWWImage		image = slim_nil;
	struct FI_ImageInfo	info;
	struct FI_DecodeImageInfo *decode_info;

	pdata = NPP2PData(instance);
	if (!pdata) {
		return;
	}

	list = PData_ImageList(pdata);
	pix = TSpecList_First(list);
	if (pix == slim_pix_nil) {
		return;
	}
	
	request = TSpecList_LockItem(list, pix);
	if (request->fPlayerID != NPP_PlayerID(instance)) {
		TSpecList_UnlockItem(list, pix);
		TSpecList_Remove(list, pix);
		decoder = PData_ImageDecoder(pdata);
		image = PData_DecodingImage(pdata);
		if (image) {
			TWWWImage_Delete(image);
			PData_SetDecodingImage(pdata, slim_nil);
		}
		if (decoder) {
			TImageDecoder_Delete(decoder);
			PData_SetImageDecoder(pdata, slim_nil);
		}
		return;
	}

	switch (request->fStatus) {
	case IMAGE_REQUEST_STATUS_READY:
		SLIM_ASSERT(PData_ImageDecoder(pdata) == slim_nil);
		SLIM_ASSERT(PData_DecodingImage(pdata) == slim_nil);
		
		decoder = ImageDecoder_New(request->fDecoderClass);
		if (!decoder) {
			goto error_exit;
		}
		browser = APA_Browser(instance);
		image = WWWImage_New(&browser->fPageDepotClass.fWWWImageClass);
		if(!image){
			goto error_exit;
		}
		
		poll = ImageDecoder_GetSize(request->fDecoderClass, request->fImageData.imageData,
									request->fImageData.imageDataLength, -1, -1, -1,
									&w, &h);
		info.width = (slim_short)w;
		info.height = (slim_short)h;
		info.hasTransparency = 1;
		
		decode_info = TFlashLitePlugin_FIGetDecodeImageBuffer(instance, request->fImageId, &info);
		if (!decode_info) {
			goto error_exit;
		}
		slim_memcpy(&request->fDecodeImageInfo, decode_info, sizeof(struct FI_DecodeImageInfo));
		request->fStatus = IMAGE_REQUEST_STATUS_DECODING;
		PData_SetImageDecoder(pdata, decoder);
		PData_SetDecodingImage(pdata, image);
		break;

	case IMAGE_REQUEST_STATUS_DECODING:
		decoder = PData_ImageDecoder(pdata);
		image = PData_DecodingImage(pdata);

		poll = TImageDecoder_Progress(decoder, image, request->fImageData.imageData,
										request->fImageData.imageDataLength,
										request->fImageData.imageDataLength, -1, -1);
		if (!(poll & SLIM_POLL_DONEBIT)) {
			TSpecList_UnlockItem(list, pix);
			return;
		}	
		if (poll & SLIM_POLL_SIGBIT) {
			goto error_exit;
		}
		TImageDecoder_Delete(decoder);
		decoder = slim_nil;
		PData_SetImageDecoder(pdata, slim_nil);

		if (!FlashLite_ConvertImage(image, &request->fDecodeImageInfo)) {
			goto error_exit;
		}
		
		TWWWImage_Delete(image);
		PData_SetDecodingImage(pdata, slim_nil);
		TFlashLitePlugin_FINotifyImageDecodeStatus(instance, request->fImageId, 0);	
		TSpecList_UnlockItem(list, pix);
		TSpecList_Remove(list, pix);
		return;
		
	default:
		break;
	}
	
	TSpecList_UnlockItem(list, pix);
	return;

error_exit:
	if (image) {
		TWWWImage_Delete(image);
		PData_SetDecodingImage(pdata, slim_nil);
	}
	if (decoder) {
		TImageDecoder_Delete(decoder);
		PData_SetImageDecoder(pdata, slim_nil);
	}
	TFlashLitePlugin_FINotifyImageDecodeStatus(instance, request->fImageId, -1);
	TSpecList_UnlockItem(list, pix);
	TSpecList_Remove(list, pix);
}


SLIM_API short
TFlashLitePlugin_SICancelImageRequest(struct MM_Object* pMMObj, unsigned long pImageId)
{
	NPP	instance;
	TFlashLitePData*	pdata;
	TFlashLiteImageRequest *request;
	TSpecList	*list;
	slim_pix	pix;

	instance = TFlashLitePlugin_GetInstance(pMMObj);
	if (!instance) {
		return 0;
	}

	pdata = NPP2PData(instance);
	list = PData_ImageList(pdata);

	pix = TSpecList_First(list);
	if (pix == slim_pix_nil) {
		SLIM_ASSERT(slim_false);
		return 0;
	}

	request = TSpecList_LocateItem(list, pix);
	if (request->fImageId == pImageId && request->fPlayerID == NPP_PlayerID(instance)) {
		TSpecList_UnlocateItem(list, pix);
		TSpecList_Remove(list, pix);
		if (PData_ImageDecoder(pdata)) {
			TImageDecoder_Delete(PData_ImageDecoder(pdata));
			PData_SetImageDecoder(pdata, slim_nil);
		}
		if (PData_DecodingImage(pdata)) {
			TWWWImage_Delete(PData_DecodingImage(pdata));
			PData_SetDecodingImage(pdata, slim_nil);
		}
		return 1;
	}
	TSpecList_UnlocateItem(list, pix);

	pix = TSpecList_Next(list, pix);
	while (pix != slim_pix_nil) {	
		request = TSpecList_LocateItem(list, pix);
		if (request->fImageId == pImageId && request->fPlayerID == NPP_PlayerID(instance)) {
			TSpecList_UnlocateItem(list, pix);
			TSpecList_Remove(list, pix);
			return 1;
		}
		TSpecList_UnlocateItem(list, pix);
		pix = TSpecList_Next(list, pix);
	}

	SLIM_ASSERT(slim_false);
	return 0;
}

#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /*SLIM_FLASHLITE_CONFIG_USE_NETFRONT_IMAGE_DECODER*/

#else 
typedef slim_opaque slim_this_is_just_a_trick;
#endif/*SLIM_CONFIG_USE_FLASHLITE*/
