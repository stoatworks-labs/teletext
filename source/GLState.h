#pragma once

#include <FFGLSDK.h>

namespace teletext
{
/**
	Everything of the host's that ProcessOpenGL and InitGL touch, put back as
	it was: the fleet's `HostGLState`, saved on the way in and restored on
	every way out (the allocation failure returns early).

	The passes left a trail the host would find: `ffglex::Scoped*` reset to 0
	on exit rather than to what was bound (the program, the vertex array, each
	texture unit, the active unit), and the render pass's four interleaved
	sampler scopes unwind wrongly -- unwinding clears unit 3, makes unit 0
	active, then "clears units 2 and 1" on unit 0, so the cells buffer stayed
	bound on unit 2 and the font on unit 1 in the host's context. The
	read-back set GL_PACK_ALIGNMENT to 1 and the cell upload
	GL_UNPACK_ALIGNMENT to 1, and both were left there (a host reading or
	uploading RGB rows that are not a multiple of four bytes gets them sheared
	from then on).

	It also gives the passes the state they assume: no blending, no depth
	test, no scissor, no culling (any of which the host may have left on, and
	each of which turns a full-screen pass into something else: blending adds
	the sixel means into the last frame's), texture unit 0 active, and no
	pixel pack or unpack buffer with rows read and written packed -- a host's
	pack buffer turns the read-back's pointer into an offset into it, and an
	unpack buffer does the same to the cell upload and the allocations' null.
*/
struct HostGLState
{
	/// The render pass binds units 0 to 3, and every allocation and upload
	/// binds on unit 0, which this makes active before any of them.
	static constexpr int kUnits = 4;

	GLint viewport[ 4 ]      = {};
	GLfloat clearColour[ 4 ] = {};
	GLboolean blend = GL_FALSE, depthTest = GL_FALSE, scissorTest = GL_FALSE, cullFace = GL_FALSE;
	GLint program = 0, vertexArray = 0, arrayBuffer = 0, packBuffer = 0, unpackBuffer = 0;
	GLint drawFramebuffer = 0, readFramebuffer = 0;
	GLint packAlignment = 4, packRowLength = 0, unpackAlignment = 4, unpackRowLength = 0;
	GLint activeTexture = GL_TEXTURE0;
	GLint textures[ kUnits ] = {};

	HostGLState()
	{
		glGetIntegerv( GL_VIEWPORT, viewport );
		glGetFloatv( GL_COLOR_CLEAR_VALUE, clearColour );
		blend       = glIsEnabled( GL_BLEND );
		depthTest   = glIsEnabled( GL_DEPTH_TEST );
		scissorTest = glIsEnabled( GL_SCISSOR_TEST );
		cullFace    = glIsEnabled( GL_CULL_FACE );
		glGetIntegerv( GL_CURRENT_PROGRAM, &program );
		glGetIntegerv( GL_VERTEX_ARRAY_BINDING, &vertexArray );
		glGetIntegerv( GL_ARRAY_BUFFER_BINDING, &arrayBuffer );
		glGetIntegerv( GL_PIXEL_PACK_BUFFER_BINDING, &packBuffer );
		glGetIntegerv( GL_PIXEL_UNPACK_BUFFER_BINDING, &unpackBuffer );
		glGetIntegerv( GL_DRAW_FRAMEBUFFER_BINDING, &drawFramebuffer );
		glGetIntegerv( GL_READ_FRAMEBUFFER_BINDING, &readFramebuffer );
		glGetIntegerv( GL_PACK_ALIGNMENT, &packAlignment );
		glGetIntegerv( GL_PACK_ROW_LENGTH, &packRowLength );
		glGetIntegerv( GL_UNPACK_ALIGNMENT, &unpackAlignment );
		glGetIntegerv( GL_UNPACK_ROW_LENGTH, &unpackRowLength );
		glGetIntegerv( GL_ACTIVE_TEXTURE, &activeTexture );
		for( int u = 0; u < kUnits; ++u )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + u ) );
			glGetIntegerv( GL_TEXTURE_BINDING_2D, &textures[ u ] );
		}
		glActiveTexture( GL_TEXTURE0 );

		glDisable( GL_BLEND );
		glDisable( GL_DEPTH_TEST );
		glDisable( GL_SCISSOR_TEST );
		glDisable( GL_CULL_FACE );
		glBindBuffer( GL_PIXEL_PACK_BUFFER, 0 );
		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, 0 );
		glPixelStorei( GL_PACK_ROW_LENGTH, 0 );
		glPixelStorei( GL_UNPACK_ROW_LENGTH, 0 );
	}

	~HostGLState()
	{
		for( int u = kUnits - 1; u >= 0; --u )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + u ) );
			glBindTexture( GL_TEXTURE_2D, static_cast< GLuint >( textures[ u ] ) );
		}
		glActiveTexture( static_cast< GLenum >( activeTexture ) );
		glUseProgram( static_cast< GLuint >( program ) );
		glBindVertexArray( static_cast< GLuint >( vertexArray ) );
		glBindBuffer( GL_ARRAY_BUFFER, static_cast< GLuint >( arrayBuffer ) );
		glBindBuffer( GL_PIXEL_PACK_BUFFER, static_cast< GLuint >( packBuffer ) );
		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, static_cast< GLuint >( unpackBuffer ) );
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, static_cast< GLuint >( drawFramebuffer ) );
		glBindFramebuffer( GL_READ_FRAMEBUFFER, static_cast< GLuint >( readFramebuffer ) );
		glPixelStorei( GL_PACK_ALIGNMENT, packAlignment );
		glPixelStorei( GL_PACK_ROW_LENGTH, packRowLength );
		glPixelStorei( GL_UNPACK_ALIGNMENT, unpackAlignment );
		glPixelStorei( GL_UNPACK_ROW_LENGTH, unpackRowLength );
		glViewport( viewport[ 0 ], viewport[ 1 ], viewport[ 2 ], viewport[ 3 ] );
		glClearColor( clearColour[ 0 ], clearColour[ 1 ], clearColour[ 2 ], clearColour[ 3 ] );
		set( GL_BLEND, blend );
		set( GL_DEPTH_TEST, depthTest );
		set( GL_SCISSOR_TEST, scissorTest );
		set( GL_CULL_FACE, cullFace );
	}

	HostGLState( const HostGLState& )            = delete;
	HostGLState& operator=( const HostGLState& ) = delete;

private:
	static void set( GLenum cap, GLboolean on )
	{
		if( on )
			glEnable( cap );
		else
			glDisable( cap );
	}
};

} // namespace teletext
