/* ******************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*  
*  File Name       : imagelogger.h
*  Description     : prototypes for image logger functions
*  Author          : MHC-Graphics@nds.com
*  Module/Component: Graphics
*********************************************************************************************/


#ifndef IMAGELOGGER_H
#define IMAGELOGGER_H

/* ************************************************************************ */

int ImageLogger_CaptureImageFromBackBuffer(uint8_t *filename, int16_t x, int16_t y, int16_t width, int16_t height);
int32_t ImageLogger_CompareImage(uint8_t * fileName, int16_t x, int16_t y, int16_t width, int16_t height, int16_t tolerance, BOOLEAN* compareStatus);
void DAL_getBackBufferScanline(int16_t x, int16_t y, uint8_t **imageData);

#endif /* IMAGELOGGER_H*/
