#pragma once

#include <FFGLSDK.h>

namespace handleman
{
/**
	The host's GL state, put back as it was found.

	Every `ffglex::Scoped*` helper clears to 0 on exit rather than restoring,
	and the output pass binds THREE units through interleaved scopes, which
	unwind wrongly: unit 2 is cleared, unit 0 made active, and then "unit 1"
	is cleared on unit 0 -- so the clip's texture stayed bound on unit 1 and
	unit 0's 2D binding was zeroed. FilmRing::Ensure leaves its own clear
	colour, program 0 and unit 0 active; the quad leaves the vertex array and
	the array buffer at 0, in InitGL as well as every draw. Resolume renders
	the rest of the composition with whatever this plugin leaves, so the
	fleet's rule (Arena 7.29) is "hand back what was found", not "hand back
	defaults".

	It also sets what the passes depend on while they draw. The ring holds
	the clip's pictures, alpha included: a host that left blending on would
	blend each capture into the layer's last picture, a scissor would clip a
	pass, culling or a colour mask would drop it, and a pixel-unpack buffer
	left bound would turn the print data's upload (and the ring's
	allocation, whose data pointer is null) into reads from the host's
	buffer. FFGL promises a host hands over default state; this does not rely
	on it. Capture in the constructor, restore in the destructor, so every
	early return puts the state back.

	Units 0 to 7 are kept, both their 2D and their 2D-array bindings (the
	ring is an array texture on unit 0); past that, the active unit's 2D
	binding is kept on its own. `hmtest --glstate` is the check.
*/
class HostGLState
{
public:
	static constexpr int kUnits = 8;

	HostGLState()
	{
		glGetIntegerv( GL_VIEWPORT, viewport );
		glGetFloatv( GL_COLOR_CLEAR_VALUE, clearColour );
		glGetBooleanv( GL_COLOR_WRITEMASK, colourMask );
		blend       = glIsEnabled( GL_BLEND );
		depthTest   = glIsEnabled( GL_DEPTH_TEST );
		cullFace    = glIsEnabled( GL_CULL_FACE );
		scissorTest = glIsEnabled( GL_SCISSOR_TEST );
		glGetIntegerv( GL_BLEND_SRC_RGB, &blendSrcRGB );
		glGetIntegerv( GL_BLEND_DST_RGB, &blendDstRGB );
		glGetIntegerv( GL_BLEND_SRC_ALPHA, &blendSrcAlpha );
		glGetIntegerv( GL_BLEND_DST_ALPHA, &blendDstAlpha );
		glGetIntegerv( GL_BLEND_EQUATION_RGB, &blendEquationRGB );
		glGetIntegerv( GL_BLEND_EQUATION_ALPHA, &blendEquationAlpha );
		glGetIntegerv( GL_CURRENT_PROGRAM, &program );
		glGetIntegerv( GL_VERTEX_ARRAY_BINDING, &vertexArray );
		glGetIntegerv( GL_ARRAY_BUFFER_BINDING, &arrayBuffer );
		glGetIntegerv( GL_DRAW_FRAMEBUFFER_BINDING, &drawFramebuffer );
		glGetIntegerv( GL_READ_FRAMEBUFFER_BINDING, &readFramebuffer );
		glGetIntegerv( GL_PIXEL_UNPACK_BUFFER_BINDING, &unpackBuffer );
		glGetIntegerv( GL_PACK_ALIGNMENT, &packAlignment );
		glGetIntegerv( GL_UNPACK_ALIGNMENT, &unpackAlignment );
		glGetIntegerv( GL_UNPACK_ROW_LENGTH, &unpackRowLength );
		glGetIntegerv( GL_UNPACK_SKIP_PIXELS, &unpackSkipPixels );
		glGetIntegerv( GL_UNPACK_SKIP_ROWS, &unpackSkipRows );
		glGetIntegerv( GL_UNPACK_IMAGE_HEIGHT, &unpackImageHeight );
		glGetIntegerv( GL_UNPACK_SKIP_IMAGES, &unpackSkipImages );
		glGetIntegerv( GL_ACTIVE_TEXTURE, &activeTexture );
		glGetIntegerv( GL_TEXTURE_BINDING_2D, &activeUnitTexture );
		for( int unit = 0; unit < kUnits; ++unit )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + unit ) );
			glGetIntegerv( GL_TEXTURE_BINDING_2D, &textures[ unit ] );
			glGetIntegerv( GL_TEXTURE_BINDING_2D_ARRAY, &arrays[ unit ] );
		}
		glActiveTexture( static_cast< GLenum >( activeTexture ) );

		//What the passes draw with: unit 0 active, so every binding of ours is
		//on a unit put back below, whichever unit the host left active.
		glActiveTexture( GL_TEXTURE0 );
		glDisable( GL_BLEND );
		glDisable( GL_DEPTH_TEST );
		glDisable( GL_CULL_FACE );
		glDisable( GL_SCISSOR_TEST );
		glColorMask( GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE );
		//The print data is uploaded from client memory, one row, and the ring
		//is allocated with no data at all.
		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, 0 );
		glPixelStorei( GL_UNPACK_ALIGNMENT, 4 );
		glPixelStorei( GL_UNPACK_ROW_LENGTH, 0 );
		glPixelStorei( GL_UNPACK_SKIP_PIXELS, 0 );
		glPixelStorei( GL_UNPACK_SKIP_ROWS, 0 );
		glPixelStorei( GL_UNPACK_IMAGE_HEIGHT, 0 );
		glPixelStorei( GL_UNPACK_SKIP_IMAGES, 0 );
	}

	~HostGLState()
	{
		glViewport( viewport[ 0 ], viewport[ 1 ], viewport[ 2 ], viewport[ 3 ] );
		glClearColor( clearColour[ 0 ], clearColour[ 1 ], clearColour[ 2 ], clearColour[ 3 ] );
		glColorMask( colourMask[ 0 ], colourMask[ 1 ], colourMask[ 2 ], colourMask[ 3 ] );
		enable( GL_BLEND, blend );
		enable( GL_DEPTH_TEST, depthTest );
		enable( GL_CULL_FACE, cullFace );
		enable( GL_SCISSOR_TEST, scissorTest );
		glBlendFuncSeparate( static_cast< GLenum >( blendSrcRGB ), static_cast< GLenum >( blendDstRGB ),
		                     static_cast< GLenum >( blendSrcAlpha ), static_cast< GLenum >( blendDstAlpha ) );
		glBlendEquationSeparate( static_cast< GLenum >( blendEquationRGB ), static_cast< GLenum >( blendEquationAlpha ) );
		glUseProgram( static_cast< GLuint >( program ) );
		glBindVertexArray( static_cast< GLuint >( vertexArray ) );
		glBindBuffer( GL_ARRAY_BUFFER, static_cast< GLuint >( arrayBuffer ) );
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, static_cast< GLuint >( drawFramebuffer ) );
		glBindFramebuffer( GL_READ_FRAMEBUFFER, static_cast< GLuint >( readFramebuffer ) );
		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, static_cast< GLuint >( unpackBuffer ) );
		glPixelStorei( GL_PACK_ALIGNMENT, packAlignment );
		glPixelStorei( GL_UNPACK_ALIGNMENT, unpackAlignment );
		glPixelStorei( GL_UNPACK_ROW_LENGTH, unpackRowLength );
		glPixelStorei( GL_UNPACK_SKIP_PIXELS, unpackSkipPixels );
		glPixelStorei( GL_UNPACK_SKIP_ROWS, unpackSkipRows );
		glPixelStorei( GL_UNPACK_IMAGE_HEIGHT, unpackImageHeight );
		glPixelStorei( GL_UNPACK_SKIP_IMAGES, unpackSkipImages );
		for( int unit = 0; unit < kUnits; ++unit )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + unit ) );
			glBindTexture( GL_TEXTURE_2D, static_cast< GLuint >( textures[ unit ] ) );
			glBindTexture( GL_TEXTURE_2D_ARRAY, static_cast< GLuint >( arrays[ unit ] ) );
		}
		glActiveTexture( static_cast< GLenum >( activeTexture ) );
		if( activeTexture - static_cast< GLint >( GL_TEXTURE0 ) >= kUnits )
			glBindTexture( GL_TEXTURE_2D, static_cast< GLuint >( activeUnitTexture ) );
	}

	HostGLState( const HostGLState& )            = delete;
	HostGLState& operator=( const HostGLState& ) = delete;

private:
	static void enable( GLenum cap, GLboolean on )
	{
		if( on )
			glEnable( cap );
		else
			glDisable( cap );
	}

	GLint viewport[ 4 ]       = {};
	GLfloat clearColour[ 4 ]  = {};
	GLboolean colourMask[ 4 ] = { GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE };
	GLboolean blend = GL_FALSE, depthTest = GL_FALSE, cullFace = GL_FALSE, scissorTest = GL_FALSE;
	GLint blendSrcRGB = 0, blendDstRGB = 0, blendSrcAlpha = 0, blendDstAlpha = 0;
	GLint blendEquationRGB = 0, blendEquationAlpha = 0;
	GLint program = 0, vertexArray = 0, arrayBuffer = 0;
	GLint drawFramebuffer = 0, readFramebuffer = 0;
	GLint unpackBuffer = 0, packAlignment = 4, unpackAlignment = 4;
	GLint unpackRowLength = 0, unpackSkipPixels = 0, unpackSkipRows = 0;
	GLint unpackImageHeight = 0, unpackSkipImages = 0;
	GLint activeTexture = GL_TEXTURE0, activeUnitTexture = 0;
	GLint textures[ kUnits ] = {};
	GLint arrays[ kUnits ]   = {};
};

} // namespace handleman
