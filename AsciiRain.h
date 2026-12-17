#pragma once
#ifndef NOMINMAX
#define NOMINMAX// windows.h min/max macros break std::min/std::max
#endif
#include <FFGLSDK.h>
#include <chrono>
#include "AsciiRainShader.h"

// ASCII Rain: the incoming picture is rendered out of falling text. Each column carries drops; a drop's
// bright head writes glyphs picked from (and coloured by) the picture, and the trail behind it fades.
class AsciiRain : public CFFGLPlugin
{
public:
	AsciiRain();
	~AsciiRain();

	FFResult InitGL( const FFGLViewportStruct* vp ) override;
	FFResult ProcessOpenGL( ProcessOpenGLStruct* pGL ) override;
	FFResult DeInitGL() override;

	FFResult SetFloatParameter( unsigned int index, float value ) override;
	float GetFloatParameter( unsigned int index ) override;

private:
	float pv[ 16 ];
	ffglex::FFGLShader shader;
	ffglex::FFGLScreenQuad quad;
	std::chrono::steady_clock::time_point lastTick;
	bool haveTick;
	double phase, flick;
};
