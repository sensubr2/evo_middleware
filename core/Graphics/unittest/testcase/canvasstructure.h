#ifndef CanvasStructure
#define CanvasStructure

struct TestDavinciDriverData:public DavinciDriverData
{
	TestDavinciDriverData(){}
	TestDavinciDriverData(int32_t x, int32_t y, int32_t width, int32_t height, void *implementationData)
	{
		DavinciDriverData::x = x;
		DavinciDriverData::y = y;
		DavinciDriverData::width = width;
		DavinciDriverData::height = height;
		DavinciDriverData::implementationData = implementationData;
	}

};

struct TestDavinciCanvas : public DavinciCanvas
{
	TestDavinciCanvas(){}
	TestDavinciCanvas(DavinciDriverData *drvData, DavinciDriver *driver1)
	{
		DavinciCanvas::driverData = drvData;
		DavinciCanvas::driverData->x = drvData->x;
		DavinciCanvas::driverData->y = drvData->y;
		DavinciCanvas::driverData->width = drvData->width;
		DavinciCanvas::driverData->height = drvData->height;
		DavinciCanvas::driverData->implementationData = drvData->implementationData;
		DavinciCanvas::driver = driver1;
		DavinciCanvas::driver->type = driver1->type;
		DavinciCanvas::driver->pfLock = driver1->pfLock;
		DavinciCanvas::driver->pfUnLock = driver1->pfUnLock;
		DavinciCanvas::driver->pfGetPointer = driver1->pfGetPointer;
		DavinciCanvas::driver->pfReleasePointer = driver1->pfReleasePointer;
		DavinciCanvas::driver->pfBytesPerPixel = driver1->pfBytesPerPixel;
	}

};

struct TestDavinciDriver : public DavinciDriver
{
	TestDavinciDriver(){}
	TestDavinciDriver(int32_t type,DRIVER_PROC_LOCK pfLock,DRIVER_PROC_UNLOCK pfUnlock,DRIVER_PROC_GETPOINTER pfgetPointer,DRIVER_PROC_RELEASEPOINTER pfReleasePointer,DRIVER_PROC_BYTESPERPIXEL BytesPerPixel1)
	{
		
		DavinciDriver::type = type;
		DavinciDriver::pfLock = pfLock;
		DavinciDriver::pfUnLock = pfUnlock;
		DavinciDriver::pfGetPointer = pfgetPointer;
		DavinciDriver::pfReleasePointer = pfReleasePointer;
		DavinciDriver::pfBytesPerPixel =  BytesPerPixel1;
		
	}
	
};

struct Testf_davinciBlitterTag:public davinci_BlitterTag
{
	Testf_davinciBlitterTag(){}
	Testf_davinciBlitterTag(int32_t fd, uint32_t capsVersion)
	{
		davinci_BlitterTag::fd = fd;
		davinci_BlitterTag::capsVersion = capsVersion;
	}

};

#endif





