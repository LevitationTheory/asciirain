#pragma once
// GLSL for ASCII Rain.

static const char kVertex[] = R"(#version 410 core
uniform vec2 MaxUV;
layout( location = 0 ) in vec4 vPosition;
layout( location = 1 ) in vec2 vUV;
out vec2 uv01;   // 0..1 over the output
out vec2 uvTex;  // 0..MaxUV over the host texture
void main()
{
	gl_Position = vPosition;
	uv01  = vUV;
	uvTex = vUV * MaxUV;
}
)";

static const char kFragment[] = R"(#version 410 core
uniform sampler2D InputTexture;
uniform vec2  uMaxUV;
uniform vec2  uRes;
uniform float uCharPx;   // character cell height in pixels
uniform float uPhase;    // fall phase (rows), accumulated on the CPU so speed changes never jump
uniform float uFlick;    // glyph change counter, accumulated on the CPU
uniform float uTrail;    // 0..1
uniform float uDensity;  // 0..1 share of columns with a drop, per layer
uniform int   uGlyphs;   // 0 Ramp, 1 Binary, 2 Katakana, 3 Mixed
uniform float uGain;
uniform float uThr;
uniform int   uColor;    // 0 Image, 1 Matrix, 2 Mono, 3 Rainbow
uniform float uHead;
uniform float uBg;
uniform int   uDir;      // 0 Down, 1 Up
in vec2 uv01;
in vec2 uvTex;
out vec4 fragColor;

// 5x5 glyphs, bit index = y * 5 + x with y from the top.
const uint RAMP[ 10 ] = uint[ 10 ]( 0u, 4194304u, 131200u, 31744u, 1016800u, 4357252u, 4554052u, 11512810u, 33423231u, 33554431u );
const uint DIG[ 2 ]   = uint[ 2 ]( 33080895u, 14815428u );
const uint KANA[ 32 ] = uint[ 32 ](
	15998976u, 4481154u, 29496288u, 31735808u, 10954752u, 36036u, 29493280u, 555136u,
	4430980u, 301248u, 104643u, 13055104u, 17109328u, 32534528u, 9062912u, 18125888u,
	15360512u, 17326736u, 2698438u, 927906u, 8591662u, 1082469u, 17326364u, 19554832u,
	2068704u, 21304415u, 4872864u, 144324u, 8797248u, 103797u, 327048u, 64544u );

float hash12( vec2 p ) { vec3 p3 = fract( vec3( p.xyx ) * 0.1031 ); p3 += dot( p3, p3.yzx + 33.33 ); return fract( ( p3.x + p3.y ) * p3.z ); }
float luma( vec3 c ) { return dot( c, vec3( 0.299, 0.587, 0.114 ) ); }
vec3 hsv2rgb( vec3 c )
{
	vec3 p = abs( fract( c.xxx + vec3( 1.0, 2.0 / 3.0, 1.0 / 3.0 ) ) * 6.0 - 3.0 );
	return c.z * mix( vec3( 1.0 ), clamp( p - 1.0, 0.0, 1.0 ), c.y );
}

float glyphBit( uint pat, vec2 loc )
{
	vec2 q = loc * 5.0;
	ivec2 i = clamp( ivec2( floor( q ) ), ivec2( 0 ), ivec2( 4 ) );
	vec2 f = fract( q );
	float gutter = step( 0.12, f.x ) * step( 0.12, f.y );
	return float( ( pat >> uint( i.y * 5 + i.x ) ) & 1u ) * gutter;
}

// One falling drop in a column. r = row counted from the top (in the fall direction).
void drop( float col, float r, float R, float layer, out float lit, out float head )
{
	float h1 = hash12( vec2( col, layer * 17.3 + 1.0 ) );
	float h2 = hash12( vec2( col + 91.7, layer * 5.1 + 2.0 ) );
	float h3 = hash12( vec2( col + 13.1, layer * 9.7 + 3.0 ) );
	float alive = step( h3, uDensity );
	float trail  = mix( 2.0, R * 1.2, uTrail * uTrail );
	float cyc    = R + trail + h2 * R * 0.5;
	float speed  = mix( 0.4, 1.0, h1 );
	float headPos = mod( uPhase * speed + h2 * cyc, cyc );
	float d = headPos - r;
	lit  = 0.0;
	head = 0.0;
	if( d >= 0.0 && d < trail )
	{
		lit  = alive * pow( 1.0 - d / trail, 1.5 );
		head = alive * step( d, 1.0 );
	}
}

void main()
{
	vec2 cell = vec2( uCharPx * 0.62, uCharPx );
	vec2 p    = vec2( uv01.x, 1.0 - uv01.y ) * uRes;   // pixels from the top-left
	vec2 g    = p / cell;
	float col = floor( g.x );
	float rowTop = floor( g.y );
	float R   = ceil( uRes.y / cell.y );
	float r   = ( uDir == 0 ) ? rowTop : R - 1.0 - rowTop;
	vec2 loc  = fract( g );

	// What the character is rendering: the picture averaged over this cell.
	vec2 cc = ( vec2( col + 0.5, rowTop + 0.5 ) * cell ) / uRes;
	vec2 cuv = vec2( cc.x, 1.0 - cc.y );
	vec3 acc = vec3( 0.0 );
	for( int k = 0; k < 5; ++k )
	{
		vec2 o = ( k == 0 ) ? vec2( 0.0 ) : vec2( ( k & 1 ) == 0 ? -0.25 : 0.25, ( k & 2 ) == 0 ? -0.25 : 0.25 );
		vec2 tuv = clamp( cuv + o * cell / uRes, vec2( 0.0 ), vec2( 1.0 ) );
		vec4 t = texture( InputTexture, tuv * uMaxUV );
		acc += t.a > 0.0 ? t.rgb / t.a : vec3( 0.0 );
	}
	vec3 cellCol = acc * 0.2;
	float lum = luma( cellCol );

	float lit0, head0, lit1, head1;
	drop( col, r, R, 0.0, lit0, head0 );
	drop( col, r, R, 1.0, lit1, head1 );
	float I = max( lit0, lit1 );
	float headF = max( head0, head1 );

	float flickId = floor( uFlick + hash12( vec2( col, rowTop ) ) * 50.0 );
	float rnd = hash12( vec2( col * 1.7 + flickId * 0.31, rowTop * 2.3 + flickId * 0.77 ) );
	int lv = int( clamp( floor( pow( lum, 0.75 ) * 9.99 ), 0.0, 9.0 ) );
	uint pat;
	if( uGlyphs == 1 )      pat = DIG[ rnd < 0.5 ? 0 : 1 ];
	else if( uGlyphs == 2 ) pat = KANA[ int( rnd * 31.99 ) ];
	else if( uGlyphs == 3 ) pat = ( headF > 0.5 || I > 0.8 ) ? KANA[ int( rnd * 31.99 ) ] : RAMP[ lv ];
	else                    pat = RAMP[ lv ];

	float gate = smoothstep( uThr, uThr + 0.15, lum );
	vec3 base;
	if( uColor == 0 )      base = min( cellCol / max( max( cellCol.r, max( cellCol.g, cellCol.b ) ), 0.3 ), vec3( 1.0 ) );
	else if( uColor == 1 ) base = vec3( 0.15, 1.0, 0.35 );
	else if( uColor == 2 ) base = vec3( 1.0 );
	else                   base = hsv2rgb( vec3( fract( col * 0.037 + uPhase * 0.02 ), 0.8, 1.0 ) );
	float shade = ( uColor == 0 ) ? 1.0 : 0.35 + 0.65 * lum;

	vec3 glyphCol = base * I * uGain * gate * shade;
	vec3 headCol  = mix( base * 1.4, vec3( 1.0 ), 0.8 ) * uGain * gate;
	glyphCol = mix( glyphCol, headCol, headF * uHead );

	vec4 s = texture( InputTexture, uvTex );
	vec3 bg = ( s.a > 0.0 ? s.rgb / s.a : vec3( 0.0 ) ) * uBg;
	vec3 rgb = clamp( glyphBit( pat, loc ) * glyphCol + bg, 0.0, 1.0 );
	fragColor = vec4( rgb * s.a, s.a );
}
)";
