/*
 * This confidential and proprietary software may be used only as
 * authorised by a licensing agreement from ARM Limited
 * (C) COPYRIGHT 2007 - 2009 ARM Limited
 * ALL RIGHTS RESERVED
 * The entire notice above must be reproduced on all authorised
 * copies and copies may only be made to the extent permitted
 * by a licensing agreement from ARM Limited.
 */

#ifndef _MDE_PROGRAM_H_
#define _MDE_PROGRAM_H_

#include <mde/templates/string.h>
#include <mde/vecmath/vecmath.h>
#include <mde/system/object.h>
#include <mde/graphics/buffer.h>
#include <mde/graphics/texture.h>


namespace MDE
{
	/**
		Represents a linked GLSL/ESSL program.
		Programs can be created using Context::createProgram().
		Use Context::setProgram() to set a program active.
		The program caches its attribute/varying/uniform locations internally,
		this increases performance compared to looking up the locations each time.
		@ingroup Graphics
	*/
	class Program: public Object
	{
	public:

		/**
			Returns the handle of the program.
			@return The handle of the program.
		*/
		virtual GLuint getHandle() = 0;

		/**
			Returns the location of a specific uniform.
			@param name The name of the uniform.
			@return The location of the uniform.
		*/
		virtual GLint getUniformLocation(String name) = 0;

		/**
			Returns the location of a specific attribute.
			@param semantic The semantic of the attribute.
			@return The location of the attribute.
			@see MDE::Semantic
		*/
		virtual GLint getAttribLocation(Semantic semantic) = 0;
		
		/**
			Returns the info log associated with the linking of the program.
			@return The info log associated with the linking of the program.
		*/
		virtual String getInfoLog() = 0;

		/**
			Returns the maximum number of available texture samplers.
			@return The maximum number of available texture samplers.
		*/
		virtual unsigned int getSamplerCount() = 0;
		
		/**
			Returns the location of the requested sampler.
			The sampler locations is cached by the program.
			@param index Index of the sampler which location is being requested.
			@return The location of the sampler
		*/
		virtual GLint getSamplerLocation(unsigned int index) = 0;
	};
}


#endif //_MDE_PROGRAM_H_
