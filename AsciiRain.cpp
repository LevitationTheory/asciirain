#include "AsciiRain.h"
#include <algorithm>
#include <cmath>
using namespace ffglex;

enum ParamType : FFUInt32
{
	PT_SIZE = 0,
	PT_SPEED,
	PT_TRAIL,
	PT_DENSITY,
	PT_GLYPHS,
	PT_FLICKER,
	PT_GAIN,
	PT_THRESH,
	PT_COLOR,
	PT_HEAD,
	PT_BG,
	PT_DIR,
	PT_NUM
};

static CFFGLPluginInfo PluginInfo(
	PluginFactory< AsciiRain >,
	"AsRn",
	"ASCII Rain",
	2, 1,
	1, 0,
	FF_EFFECT,
	"The incoming picture rendered out of falling text",
	"ASCII Rain" );

AsciiRain::AsciiRain() : haveTick( false ), phase( 0.0 ), flick( 0.0 )
{
	std::fill( pv, pv + 16, 0.0f );
	pv[ PT_SIZE ]    = 0.3f;
	pv[ PT_SPEED ]   = 0.4f;
	pv[ PT_TRAIL ]   = 0.5f;
	pv[ PT_DENSITY ] = 0.7f;
	pv[ PT_GLYPHS ]  = 3.0f;// Mixed
	pv[ PT_FLICKER ] = 0.4f;
	pv[ PT_GAIN ]    = 0.6f;
	pv[ PT_THRESH ]  = 0.1f;
	pv[ PT_COLOR ]   = 0.0f;// Image
	pv[ PT_HEAD ]    = 0.7f;
	pv[ PT_BG ]      = 0.0f;
	pv[ PT_DIR ]     = 0.0f;// Down

	SetMinInputs( 1 );
	SetMaxInputs( 1 );

	SetParamInfof( PT_SIZE, "Char Size", FF_TYPE_STANDARD );
	SetParamInfof( PT_SPEED, "Fall Speed", FF_TYPE_STANDARD );
	SetParamInfof( PT_TRAIL, "Trail", FF_TYPE_STANDARD );
	SetParamInfof( PT_DENSITY, "Density", FF_TYPE_STANDARD );
	SetOptionParamInfo( PT_GLYPHS, "Glyphs", 4, pv[ PT_GLYPHS ] );
	SetParamElementInfo( PT_GLYPHS, 0, "Ramp", 0.0f );
	SetParamElementInfo( PT_GLYPHS, 1, "Binary", 1.0f );
	SetParamElementInfo( PT_GLYPHS, 2, "Katakana", 2.0f );
	SetParamElementInfo( PT_GLYPHS, 3, "Mixed", 3.0f );
	SetParamInfof( PT_FLICKER, "Flicker", FF_TYPE_STANDARD );
	SetParamInfof( PT_GAIN, "Brightness", FF_TYPE_STANDARD );
	SetParamInfof( PT_THRESH, "Threshold", FF_TYPE_STANDARD );
	SetOptionParamInfo( PT_COLOR, "Color", 4, pv[ PT_COLOR ] );
	SetParamElementInfo( PT_COLOR, 0, "Image", 0.0f );
	SetParamElementInfo( PT_COLOR, 1, "Matrix", 1.0f );
	SetParamElementInfo( PT_COLOR, 2, "Mono", 2.0f );
	SetParamElementInfo( PT_COLOR, 3, "Rainbow", 3.0f );
	SetParamInfof( PT_HEAD, "Head Glow", FF_TYPE_STANDARD );
	SetParamInfof( PT_BG, "Background", FF_TYPE_STANDARD );
	SetOptionParamInfo( PT_DIR, "Direction", 2, pv[ PT_DIR ] );
	SetParamElementInfo( PT_DIR, 0, "Down", 0.0f );
	SetParamElementInfo( PT_DIR, 1, "Up", 1.0f );

	FFGLLog::LogToHost( "Created ASCII Rain" );
}

AsciiRain::~AsciiRain() {}

FFResult AsciiRain::SetFloatParameter( unsigned int index, float value )
{
	if( index >= PT_NUM )
		return FF_FAIL;
	pv[ index ] = value;
	return FF_SUCCESS;
}

float AsciiRain::GetFloatParameter( unsigned int index )
{
	return index < PT_NUM ? pv[ index ] : 0.0f;
}

FFResult AsciiRain::InitGL( const FFGLViewportStruct* vp )
{
	if( !quad.Initialise() )
		return FF_FAIL;
	if( !shader.Compile( kVertex, kFragment ) )
	{
		quad.Release();
		return FF_FAIL;
	}
	haveTick = false;
	return CFFGLPlugin::InitGL( vp );
}

FFResult AsciiRain::DeInitGL()
{
	shader.FreeGLResources();
	quad.Release();
	return FF_SUCCESS;
}

FFResult AsciiRain::ProcessOpenGL( ProcessOpenGLStruct* pGL )
{
	if( pGL->numInputTextures < 1 || pGL->inputTextures[ 0 ] == NULL )
		return FF_FAIL;

	// Phases are accumulated here (not computed from absolute time) so moving a slider never makes the rain jump.
	auto now  = std::chrono::steady_clock::now();
	double dt = 0.0;
	if( haveTick )
		dt = std::min( 0.1, std::chrono::duration< double >( now - lastTick ).count() );
	lastTick = now;
	haveTick = true;
	phase += dt * ( 1.5 + 45.0 * pv[ PT_SPEED ] );// rows per second at the fastest column
	flick += dt * pv[ PT_FLICKER ] * pv[ PT_FLICKER ] * 30.0;
	phase = std::fmod( phase, 100000.0 );
	flick = std::fmod( flick, 100000.0 );

	const GLboolean wasBlend = glIsEnabled( GL_BLEND );
	const GLboolean wasDepth = glIsEnabled( GL_DEPTH_TEST );
	glDisable( GL_BLEND );
	glDisable( GL_DEPTH_TEST );

	glUseProgram( shader.GetGLID() );
	glActiveTexture( GL_TEXTURE0 );
	glBindTexture( GL_TEXTURE_2D, pGL->inputTextures[ 0 ]->Handle );
	FFGLTexCoords maxCoords = GetMaxGLTexCoords( *pGL->inputTextures[ 0 ] );
	shader.Set( "InputTexture", 0 );
	shader.Set( "MaxUV", maxCoords.s, maxCoords.t );
	shader.Set( "uMaxUV", maxCoords.s, maxCoords.t );
	shader.Set( "uRes", (float)currentViewport.width, (float)currentViewport.height );
	shader.Set( "uCharPx", 6.0f + 42.0f * pv[ PT_SIZE ] );
	shader.Set( "uPhase", (float)phase );
	shader.Set( "uFlick", (float)flick );
	shader.Set( "uTrail", pv[ PT_TRAIL ] );
	shader.Set( "uDensity", pv[ PT_DENSITY ] );
	shader.Set( "uGlyphs", (int)( pv[ PT_GLYPHS ] + 0.5f ) );
	shader.Set( "uGain", 0.5f + 1.5f * pv[ PT_GAIN ] );
	shader.Set( "uThr", pv[ PT_THRESH ] );
	shader.Set( "uColor", (int)( pv[ PT_COLOR ] + 0.5f ) );
	shader.Set( "uHead", pv[ PT_HEAD ] );
	shader.Set( "uBg", pv[ PT_BG ] );
	shader.Set( "uDir", (int)( pv[ PT_DIR ] + 0.5f ) );
	quad.Draw();

	glBindTexture( GL_TEXTURE_2D, 0 );
	glUseProgram( 0 );
	if( wasBlend ) glEnable( GL_BLEND );
	if( wasDepth ) glEnable( GL_DEPTH_TEST );
	return FF_SUCCESS;
}
