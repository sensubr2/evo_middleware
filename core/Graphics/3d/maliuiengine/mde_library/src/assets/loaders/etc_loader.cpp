/*
* This confidential and proprietary software may be used only as
* authorised by a licensing agreement from ARM Limited
* (C) COPYRIGHT 2007 - 2009 ARM Limited
* ALL RIGHTS RESERVED
* The entire notice above must be reproduced on all authorised
* copies and copies may only be made to the extent permitted
* by a licensing agreement from ARM Limited.
*/

#include <mde/assets/loaders/etc_loader.h>
#include <mde/assets/bitmap2d_asset.h>
#include <mde/system/file_system.h>
#include <mde/system/input_stream.h>

typedef void* DAVINCI_MEM_HANDLE;
typedef unsigned int STATUS;
#define DAVINCI_HEAP_USER_BITMAP_LOADER_3D (26)
extern "C"  STATUS daVinciHEAP_releaseMoveableBlock(DAVINCI_MEM_HANDLE h);
extern "C" DAVINCI_MEM_HANDLE daVinciHEAP_allocateMoveableBlock(int size, int user);
extern "C" void *daVinciHEAP_lock(DAVINCI_MEM_HANDLE h);


namespace MDE
{
	enum TextureTypes
	{
		ETC1_RGB_NO_MIPMAPS = 0
	};

	static int compressParams[16][4];

	static const int unscramble[] = {2, 3, 1, 0};


	/************************************************************************************/
	// Implementation functions (Most are defined at the end of the file as they are long)

	static void readCompressParams();

	static void decompressBlockDiffFlip(unsigned int blockPart1, 
		unsigned int blockPart2, 
		unsigned char *img,
		int width,
		int height,
		int startx,
		int starty);

	static unsigned short readBigEndian2ByteWord(InputStream *is);
	static unsigned int readBigEndian4ByteWord(InputStream *is);

	static inline int GETBITSHIGH(int blockPart, int size, int startPos)
	{
		return ( (blockPart) >> (((startPos)-32)-(size)+1) ) & ((1<<(size)) -1);
	}

	static inline int GETBITS(int blockPart, int size, int startPos)
	{
		return ( (blockPart) >> ((startPos)-(size)+1) ) & ((1<<(size)) -1);
	}

	static inline unsigned char &RED(unsigned char *img, int width, int x, int y)  
	{
		return img[3*(y*width+x)+0];
	}

	static inline unsigned char &GREEN(unsigned char *img, int width, int x, int y) 
	{
		return img[3*(y*width+x)+1];
	}

	static inline unsigned char &BLUE(unsigned char *img, int width, int x, int y) 
	{
		return img[3*(y*width+x)+2];
	}

	static inline int CLAMP(int ll, int x, int ul) 
	{
		return (((x)<(ll)) ? (ll) : (((x)>(ul)) ? (ul) : (x)));
	}

	
	/*************************************************************************/
	// Class functions

	ETCBitmap2DLoader* ETCBitmap2DLoader::create()
	{
		return new ETCBitmap2DLoader();
	}

	bool ETCBitmap2DLoader::canLoad( Asset::Type type )
	{
		return (type == Asset::TYPE_BITMAP2D);
	}

	Asset* ETCBitmap2DLoader::loadAsset(Asset::Type type, InputStream* stream, Proxy* proxy)
	{
		if (!canLoad(type))
		{
			return NULL;
		}
		void *imgBmHandle = 0;
		void *newimgBmHandle = 0;
		unsigned int streamPos = stream->getPosition();

		// Load table
		readCompressParams();

		unsigned char magic[4];
		stream->read_libc(&magic[0], sizeof(unsigned char), 1);
		stream->read_libc(&magic[1], sizeof(unsigned char), 1);
		stream->read_libc(&magic[2], sizeof(unsigned char), 1);
		stream->read_libc(&magic[3], sizeof(unsigned char), 1);

		if(!(magic[0] == 'P' && magic[1] == 'K' && magic[2] == 'M' && magic[3] == ' '))
		{
			stream->setPosition(streamPos);
			return NULL;
		}

		unsigned char version[2];
		stream->read_libc(&version[0], sizeof(unsigned char), 1);
		stream->read_libc(&version[1], sizeof(unsigned char), 1);

		if(!(version[0] == '1' && version[1] == '0'))
		{
			stream->setPosition(streamPos);
			return NULL;
		}

		unsigned short texture_type = readBigEndian2ByteWord(stream);
		if(texture_type != ETC1_RGB_NO_MIPMAPS)
		{
			stream->setPosition(streamPos);
			return NULL;
		}
		
		// Read expanded height and width from the file
		int width = readBigEndian2ByteWord(stream);
		int height = readBigEndian2ByteWord(stream);

		// Read the actual height and width from the file
		int activeWidth = readBigEndian2ByteWord(stream);
		int activeHeight = readBigEndian2ByteWord(stream);


		/* Bon: Allocating memory from contigmem */
		//unsigned char *image = new unsigned char[3*width*height];
		imgBmHandle = (void*) daVinciHEAP_allocateMoveableBlock(3 * width * height, DAVINCI_HEAP_USER_BITMAP_LOADER_3D);
		unsigned char* image = (unsigned char*) daVinciHEAP_lock(imgBmHandle);
		unsigned char* newImage = 0;
		
		unsigned int blockPart1 = 0;
		unsigned int blockPart2 = 0;
		for(int y=0;y<height/4;y++)
		{
			for(int x=0;x<width/4;x++)
			{
				blockPart1 = readBigEndian4ByteWord(stream);
				blockPart2 = readBigEndian4ByteWord(stream);

				decompressBlockDiffFlip(blockPart1, blockPart2, image, width, height,4*x,4*y);
			}
		}

		// Extract the active pixels from image.
		if( !(height == activeHeight && width == activeWidth) )
		{
//			unsigned char *newImage = new unsigned char[3*width*height];
			newimgBmHandle = (void*) daVinciHEAP_allocateMoveableBlock(3 * width * height, DAVINCI_HEAP_USER_BITMAP_LOADER_3D);
			newImage = (unsigned char*) daVinciHEAP_lock(newimgBmHandle);
			// Convert from total area to active area:
			for(int yy = 0; yy<activeHeight; yy++)
			{
				for(int xx = 0; xx< activeWidth; xx++)
				{
					newImage[ (yy*activeWidth)*3 + xx*3 + 0 ] = image[ (yy*width)*3 + xx*3 + 0];
					newImage[ (yy*activeWidth)*3 + xx*3 + 1 ] = image[ (yy*width)*3 + xx*3 + 1];
					newImage[ (yy*activeWidth)*3 + xx*3 + 2 ] = image[ (yy*width)*3 + xx*3 + 2];
				}
			}

			//delete[] image;
			daVinciHEAP_releaseMoveableBlock(imgBmHandle);
			imgBmHandle = 0;
			image = 0;
		}

		Bitmap2DAsset* bitmap = Bitmap2DAsset::create(width, height, GL_RGB);
		MDE_CHECK(NULL != bitmap, "Out of memory while creating bitmap for ETC texture");
		bitmap->setData(newImage);

		//delete[] image;
		daVinciHEAP_releaseMoveableBlock(newimgBmHandle);
		newimgBmHandle = 0;
		newImage = 0;

		return bitmap;
	}

	String ETCBitmap2DLoader::getClassName()
	{
		return "ETCBitmap2DLoader";
	}


	/*************************************************************************/
	// private:

	ETCBitmap2DLoader::ETCBitmap2DLoader()
		: Loader()
	{
		readCompressParams();


	}



	/*************************************************************************/
	// Implementation functions:

	void readCompressParams(void)
	{
		compressParams[0][0]  =   -8; compressParams[0][1]  =  -2; 
		compressParams[0][2]  =    2; compressParams[0][3]  =   8;
		compressParams[1][0]  =   -8; compressParams[1][1]  =  -2; 
		compressParams[1][2]  =    2; compressParams[1][3]  =   8;
		compressParams[2][0]  =  -17; compressParams[2][1]  =  -5; 
		compressParams[2][2]  =    5; compressParams[2][3]  =  17;
		compressParams[3][0]  =  -17; compressParams[3][1]  =  -5; 
		compressParams[3][2]  =    5; compressParams[3][3]  =  17;
		compressParams[4][0]  =  -29; compressParams[4][1]  =  -9; 
		compressParams[4][2]  =    9; compressParams[4][3]  =  29;
		compressParams[5][0]  =  -29; compressParams[5][1]  =  -9; 
		compressParams[5][2]  =    9; compressParams[5][3]  =  29;
		compressParams[6][0]  =  -42; compressParams[6][1]  = -13; 
		compressParams[6][2]  =   13; compressParams[6][3]  =  42;
		compressParams[7][0]  =  -42; compressParams[7][1]  = -13; 
		compressParams[7][2]  =   13; compressParams[7][3]  =  42;
		compressParams[8][0]  =  -60; compressParams[8][1]  = -18; 
		compressParams[8][2]  =   18; compressParams[8][3]  =  60;
		compressParams[9][0]  =  -60; compressParams[9][1]  = -18; 
		compressParams[9][2]  =   18; compressParams[9][3]  =  60;
		compressParams[10][0] =  -80; compressParams[10][1] = -24; 
		compressParams[10][2] =   24; compressParams[10][3] =  80;
		compressParams[11][0] =  -80; compressParams[11][1] = -24; 
		compressParams[11][2] =   24; compressParams[11][3] =  80;
		compressParams[12][0] = -106; compressParams[12][1] = -33; 
		compressParams[12][2] =   33; compressParams[12][3] = 106;
		compressParams[13][0] = -106; compressParams[13][1] = -33; 
		compressParams[13][2] =   33; compressParams[13][3] = 106;
		compressParams[14][0] = -183; compressParams[14][1] = -47; 
		compressParams[14][2] =   47; compressParams[14][3] = 183;
		compressParams[15][0] = -183; compressParams[15][1] = -47; 
		compressParams[15][2] =   47; compressParams[15][3] = 183;
	}

	void decompressBlockDiffFlip(unsigned int block_part1, 
	                                                unsigned int block_part2, 
	                                                unsigned char *img,
	                                                int width,
	                                                int height,
	                                                int startx,
	                                                int starty)
	{
		unsigned char avg_color[3], enc_color1[3], enc_color2[3];
		char diff[3];
		int table;
		int index,shift;
		int r,g,b;
		int diffbit;
		int flipbit;

		diffbit = (GETBITSHIGH(block_part1, 1, 33));
		flipbit = (GETBITSHIGH(block_part1, 1, 32));

		if( !diffbit )
		{

			// We have diffbit = 0.

			// First decode left part of block.
			avg_color[0]= GETBITSHIGH(block_part1, 4, 63);
			avg_color[1]= GETBITSHIGH(block_part1, 4, 55);
			avg_color[2]= GETBITSHIGH(block_part1, 4, 47);

			// Here, we should really multiply by 17 instead of 16. This can
			// be done by just copying the four lower bits to the upper ones
			// while keeping the lower bits.
			avg_color[0] |= (avg_color[0] <<4);
			avg_color[1] |= (avg_color[1] <<4);
			avg_color[2] |= (avg_color[2] <<4);

			table = GETBITSHIGH(block_part1, 3, 39) << 1;


			unsigned int pixel_indices_MSB, pixel_indices_LSB;

			pixel_indices_MSB = GETBITS(block_part2, 16, 31);
			pixel_indices_LSB = GETBITS(block_part2, 16, 15);

			if( (flipbit) == 0 )
			{
				// We should not flip
				shift = 0;
				for(int x=startx; x<startx+2; x++)
				{
					for(int y=starty; y<starty+4; y++)
					{
						index  = ((pixel_indices_MSB >> shift) & 1) << 1;
						index |= ((pixel_indices_LSB >> shift) & 1);
						shift++;
						index=unscramble[index];

						r=RED(img,width,x,y)  =CLAMP(0,avg_color[0]+compressParams[table][index],255);
						g=GREEN(img,width,x,y)=CLAMP(0,avg_color[1]+compressParams[table][index],255);
						b=BLUE(img,width,x,y) =CLAMP(0,avg_color[2]+compressParams[table][index],255);
					}
				}
			}
			else
			{
				// We should flip
				shift = 0;
				for(int x=startx; x<startx+4; x++)
				{
					for(int y=starty; y<starty+2; y++)
					{
						index  = ((pixel_indices_MSB >> shift) & 1) << 1;
						index |= ((pixel_indices_LSB >> shift) & 1);
						shift++;
						index=unscramble[index];

						r=RED(img,width,x,y)  =CLAMP(0,avg_color[0]+compressParams[table][index],255);
						g=GREEN(img,width,x,y)=CLAMP(0,avg_color[1]+compressParams[table][index],255);
						b=BLUE(img,width,x,y) =CLAMP(0,avg_color[2]+compressParams[table][index],255);
					}
					shift+=2;
				}
			}

			// Now decode other part of block. 
			avg_color[0]= GETBITSHIGH(block_part1, 4, 59);
			avg_color[1]= GETBITSHIGH(block_part1, 4, 51);
			avg_color[2]= GETBITSHIGH(block_part1, 4, 43);

			// Here, we should really multiply by 17 instead of 16. This can
			// be done by just copying the four lower bits to the upper ones
			// while keeping the lower bits.
			avg_color[0] |= (avg_color[0] <<4);
			avg_color[1] |= (avg_color[1] <<4);
			avg_color[2] |= (avg_color[2] <<4);

			table = GETBITSHIGH(block_part1, 3, 36) << 1;
			pixel_indices_MSB = GETBITS(block_part2, 16, 31);
			pixel_indices_LSB = GETBITS(block_part2, 16, 15);

			if( (flipbit) == 0 )
			{
				// We should not flip
				shift=8;
				for(int x=startx+2; x<startx+4; x++)
				{
					for(int y=starty; y<starty+4; y++)
					{
						index  = ((pixel_indices_MSB >> shift) & 1) << 1;
						index |= ((pixel_indices_LSB >> shift) & 1);
						shift++;
						index=unscramble[index];

						r=RED(img,width,x,y)  =CLAMP(0,avg_color[0]+compressParams[table][index],255);
						g=GREEN(img,width,x,y)=CLAMP(0,avg_color[1]+compressParams[table][index],255);
						b=BLUE(img,width,x,y) =CLAMP(0,avg_color[2]+compressParams[table][index],255);

					}
				}
			}
			else
			{
				// We should flip
				shift=2;
				for(int x=startx; x<startx+4; x++)
				{
					for(int y=starty+2; y<starty+4; y++)
					{
						index  = ((pixel_indices_MSB >> shift) & 1) << 1;
						index |= ((pixel_indices_LSB >> shift) & 1);
						shift++;
						index=unscramble[index];

						r=RED(img,width,x,y)  =CLAMP(0,avg_color[0]+compressParams[table][index],255);
						g=GREEN(img,width,x,y)=CLAMP(0,avg_color[1]+compressParams[table][index],255);
						b=BLUE(img,width,x,y) =CLAMP(0,avg_color[2]+compressParams[table][index],255);

					}
					shift += 2;
				}
			}

		}
		else
		{
			// We have diffbit = 1. 

			//      63 62 61 60 59 58 57 56 55 54 53 52 51 50 49 48 47 46 45 44 43 42 41 40 39 38 37 36 35 34  33  32 
			//      ---------------------------------------------------------------------------------------------------
			//     | base col1    | dcol 2 | base col1    | dcol 2 | base col 1   | dcol 2 | table  | table  |diff|flip|
			//     | R1' (5 bits) | dR2    | G1' (5 bits) | dG2    | B1' (5 bits) | dB2    | cw 1   | cw 2   |bit |bit |
			//      ---------------------------------------------------------------------------------------------------
			// 
			// 
			//     c) bit layout in bits 31 through 0 (in both cases)
			// 
			//      31 30 29 28 27 26 25 24 23 22 21 20 19 18 17 16 15 14 13 12 11 10  9  8  7  6  5  4  3   2   1  0
			//      --------------------------------------------------------------------------------------------------
			//     |       most significant pixel index bits       |         least significant pixel index bits       |  
			//     | p| o| n| m| l| k| j| i| h| g| f| e| d| c| b| a| p| o| n| m| l| k| j| i| h| g| f| e| d| c | b | a |
			//      --------------------------------------------------------------------------------------------------      


			// First decode left part of block.
			enc_color1[0]= GETBITSHIGH(block_part1, 5, 63);
			enc_color1[1]= GETBITSHIGH(block_part1, 5, 55);
			enc_color1[2]= GETBITSHIGH(block_part1, 5, 47);


			// Expand from 5 to 8 bits
			avg_color[0] = (enc_color1[0] <<3) | (enc_color1[0] >> 2);
			avg_color[1] = (enc_color1[1] <<3) | (enc_color1[1] >> 2);
			avg_color[2] = (enc_color1[2] <<3) | (enc_color1[2] >> 2);


			table = GETBITSHIGH(block_part1, 3, 39) << 1;

			unsigned int pixel_indices_MSB, pixel_indices_LSB;

			pixel_indices_MSB = GETBITS(block_part2, 16, 31);
			pixel_indices_LSB = GETBITS(block_part2, 16, 15);

			if( (flipbit) == 0 )
			{
				// We should not flip
				shift = 0;
				for(int x=startx; x<startx+2; x++)
				{
					for(int y=starty; y<starty+4; y++)
					{
						index  = ((pixel_indices_MSB >> shift) & 1) << 1;
						index |= ((pixel_indices_LSB >> shift) & 1);
						shift++;
						index=unscramble[index];

						r=RED(img,width,x,y)  =CLAMP(0,avg_color[0]+compressParams[table][index],255);
						g=GREEN(img,width,x,y)=CLAMP(0,avg_color[1]+compressParams[table][index],255);
						b=BLUE(img,width,x,y) =CLAMP(0,avg_color[2]+compressParams[table][index],255);


					}
				}
			}
			else
			{
				// We should flip
				shift = 0;
				for(int x=startx; x<startx+4; x++)
				{
					for(int y=starty; y<starty+2; y++)
					{
						index  = ((pixel_indices_MSB >> shift) & 1) << 1;
						index |= ((pixel_indices_LSB >> shift) & 1);
						shift++;
						index=unscramble[index];

						r=RED(img,width,x,y)  =CLAMP(0,avg_color[0]+compressParams[table][index],255);
						g=GREEN(img,width,x,y)=CLAMP(0,avg_color[1]+compressParams[table][index],255);
						b=BLUE(img,width,x,y) =CLAMP(0,avg_color[2]+compressParams[table][index],255);
					}
					shift+=2;
				}
			}


			// Now decode right part of block. 


			diff[0]= GETBITSHIGH(block_part1, 3, 58);
			diff[1]= GETBITSHIGH(block_part1, 3, 50);
			diff[2]= GETBITSHIGH(block_part1, 3, 42);

			enc_color2[0]= enc_color1[0] + diff[0];
			enc_color2[1]= enc_color1[1] + diff[1];
			enc_color2[2]= enc_color1[2] + diff[2];

			// Extend sign bit to entire byte. 
			diff[0] = (diff[0] << 5);
			diff[1] = (diff[1] << 5);
			diff[2] = (diff[2] << 5);
			diff[0] = diff[0] >> 5;
			diff[1] = diff[1] >> 5;
			diff[2] = diff[2] >> 5;

			//  Calculale second color
			enc_color2[0]= enc_color1[0] + diff[0];
			enc_color2[1]= enc_color1[1] + diff[1];
			enc_color2[2]= enc_color1[2] + diff[2];

			// Expand from 5 to 8 bits
			avg_color[0] = (enc_color2[0] <<3) | (enc_color2[0] >> 2);
			avg_color[1] = (enc_color2[1] <<3) | (enc_color2[1] >> 2);
			avg_color[2] = (enc_color2[2] <<3) | (enc_color2[2] >> 2);


			table = GETBITSHIGH(block_part1, 3, 36) << 1;
			pixel_indices_MSB = GETBITS(block_part2, 16, 31);
			pixel_indices_LSB = GETBITS(block_part2, 16, 15);

			if( (flipbit) == 0 )
			{
				// We should not flip
				shift=8;
				for(int x=startx+2; x<startx+4; x++)
				{
					for(int y=starty; y<starty+4; y++)
					{
						index  = ((pixel_indices_MSB >> shift) & 1) << 1;
						index |= ((pixel_indices_LSB >> shift) & 1);
						shift++;
						index=unscramble[index];

						r=RED(img,width,x,y)  =CLAMP(0,avg_color[0]+compressParams[table][index],255);
						g=GREEN(img,width,x,y)=CLAMP(0,avg_color[1]+compressParams[table][index],255);
						b=BLUE(img,width,x,y) =CLAMP(0,avg_color[2]+compressParams[table][index],255);

					}
				}
			}
			else
			{
				// We should flip
				shift=2;
				for(int x=startx; x<startx+4; x++)
				{
					for(int y=starty+2; y<starty+4; y++)
					{
						index  = ((pixel_indices_MSB >> shift) & 1) << 1;
						index |= ((pixel_indices_LSB >> shift) & 1);
						shift++;
						index=unscramble[index];

						r=RED(img,width,x,y)  =CLAMP(0,avg_color[0]+compressParams[table][index],255);
						g=GREEN(img,width,x,y)=CLAMP(0,avg_color[1]+compressParams[table][index],255);
						b=BLUE(img,width,x,y) =CLAMP(0,avg_color[2]+compressParams[table][index],255);
					}
					shift += 2;
				}
			}
		}
	}

	unsigned short readBigEndian2ByteWord(InputStream *is)
	{
		unsigned char bytes[2];

		is->read_libc(&bytes[0], 1, 1);
		is->read_libc(&bytes[1], 1, 1);
		
		unsigned short block = 0;
		block |= bytes[0];
		block = block << 8;
		block |= bytes[1];

		return block;
		
	}

	unsigned int readBigEndian4ByteWord(InputStream *is)
	{
		unsigned char bytes[4];

		is->read_libc(&bytes[0], 1, 1);
		is->read_libc(&bytes[1], 1, 1);
		is->read_libc(&bytes[2], 1, 1);
		is->read_libc(&bytes[3], 1, 1);


		unsigned int block = 0;

		block |= bytes[0];
		block = block << 8;
		block |= bytes[1];
		block = block << 8;
		block |= bytes[2];
		block = block << 8;
		block |= bytes[3];

		return block;
	}
}
