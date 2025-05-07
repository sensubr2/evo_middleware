/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_TEXT_ASSET_H_
#define _MDE_TEXT_ASSET_H_

#include <mde/templates/string.h>
#include <mde/assets/asset.h>

namespace MDE
{
	/**
		Encapsulates a text asset and metadata.
		@ingroup Assets
	*/
	class TextAsset : public Asset
	{
	private:
		/**
			String containing the text data of the asset
		*/
		String data;
		
		/**
			Private constructor, use create() to instanciate.
			@param s The string to encapsulate
		*/
		TextAsset(String s);
	
	protected:
		/**
			Protected default destructor.
		*/
		virtual ~TextAsset();		

	public:
		/**
			Creates a new TextAsset instance.
			@param s The string to encapsulate
		*/
		static TextAsset* create(String s);

		/**
			Returns the text data from the TextAsset.
			@return The text data from the TextAsset.
		*/
		String getString();
		
		/* Inherited from Asset */
		virtual Type getType();
		
		/* Inherited from Object */
		virtual String getClassName();
	};
}

#endif //_MDE_TEXT_ASSET_H_
