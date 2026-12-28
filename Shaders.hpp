#pragma once
const char* vs=R"glsl(
attribute vec4 a_position;
attribute vec2 a_texCoord;
attribute vec4 a_color;
uniform vec3 uAxisX;
uniform vec3 uAxisY;
uniform vec4 uParams;
uniform vec4 uOptions;
varying vec2 patternDir;

varying vec2 uv;
varying vec2 pos;
varying float opacity;
void main(){
 gl_Position=CC_MVPMatrix*a_position;
 uv=a_texCoord;
 vec3 local=vec3(a_position.xy,1.0);
 pos=vec2(dot(local,uAxisX),dot(local,uAxisY));
 float angle=uParams.y;
 if(abs(uParams.w)==4.0 && uOptions.z>0.5)angle+=uParams.x*6.2831853;
 patternDir=vec2(cos(angle),sin(angle));
 opacity=a_color.a;
}
)glsl";
const char* fs=R"glsl(
#ifdef GL_ES
precision highp float;
precision mediump int;
#endif
varying vec2 patternDir;
varying vec2 uv;
varying vec2 pos;
varying float opacity;
uniform vec4 uParams;
uniform vec4 uOptions;
uniform vec2 uFade;
uniform vec4 uHistory[8];
uniform vec2 uEcho;
float traceAt(int index){
 int block=index/4;
 return uHistory[block][index-4*block];
}
uniform sampler2D CC_Texture0;
#ifdef GL_ES
uniform highp sampler2D uImage;
#else
uniform sampler2D uImage;
#endif
uniform float uHard;
uniform float uFootprint;
uniform float uMorph;
vec3 sampleStrip(float h,float s,bool cycle){
 float f=cycle?fract(h):clamp(h,0.0,1.0);
 float x=f*(cycle?2048.0:2047.0);
 if(uHard>0.5)x=min(floor(f*2048.0),2047.0);
 // Hardware interpolation mixes adjacent stops and the two palette rows.
 vec3 rgb=texture2D(uImage,vec2((x+0.5)/2048.0,0.25+0.5*uMorph)).rgb;
 return mix(vec3(1.0),rgb,s);
}
vec3 spectrum(float h,float s,bool cycle){
 if(uFootprint<=0.0)return sampleStrip(h,s,cycle);
 // Integrate hard boundaries over one displayed pixel.
 float span=uFootprint;
#ifndef GL_ES
 // Evaluate the local slope before wrapping so seams do not inflate the filter.
 span=clamp(length(vec2(dFdx(h),dFdy(h))),0.00001,0.06);
#endif
 vec3 lo=sampleStrip(h-span*0.5,s,cycle);
 vec3 hi=sampleStrip(h+span*0.5,s,cycle);
 if(all(equal(lo,hi)))return lo;
 // Locate the discontinuity to within 1/64 of a screen pixel.
 float edge=0.0,stepSize=0.25;
 for(int k=0;k<6;k++){
   vec3 mid=sampleStrip(h+edge*span,s,cycle);
   edge+=all(equal(mid,lo))?stepSize:-stepSize;
   stepSize*=0.5;
 }
 return mix(hi,lo,0.5+edge);
}
void main(){
 bool wave=uOptions.w< -5.0;
 vec4 src=wave?vec4(1.0):texture2D(CC_Texture0,uv);
 float phase=uParams.x;
 float angle=uParams.y;
 float mode=abs(uParams.w);
 if(mode==4.0 && uOptions.z>0.5){
   phase=0.0;
 }
 if(uParams.w<0.0 && length(pos)>0.5)discard;
 // Native streaks use UV rather than world coordinates. Retain the
 // texture RGB and fade. Untintable trails bypass this program entirely.
 vec2 point=!wave && uOptions.w< -0.25 ? uv.yx-vec2(0.5) : pos;
 vec2 p=point*uParams.z;
 vec2 dir=patternDir;
 float h=phase;
 float sat=uOptions.x;
 if(mode<1.5) h+=dot(p,dir);
 else if(mode<2.5){
   float r=length(p);
   h+=(r>0.00001?atan(p.y,p.x):0.0)/6.2831853+angle/6.2831853;
   
 }
 vec3 col;
 if(mode>6.5){
   float axis=dot(p,dir)*uEcho.x+0.5;
   float along=mode>7.5?(uEcho.x>1.0?1.0-abs(mod(axis,2.0)-1.0):clamp(axis,0.0,1.0)):axis;
   float across=dot(point,vec2(-dir.y,dir.x));
   // Project one history across the rotated square. Length controls the
   // carrier wave, never the number of copies of a recorded jump.
   float span=abs(dir.x)+abs(dir.y);
   float historyU=clamp(0.5+dot(point,dir)*uEcho.x/span,0.0,1.0);
   float t=(mode>7.5?along:historyU)*31.0;
   int i=int(floor(t));
   float v=mix(traceAt(i),traceAt(i<31?i+1:31),fract(t));
   if(mode<7.5 && uEcho.y>0.5)v=sin(6.2831853*(along*1.35-phase))*.72;
   // Each cross-section spans one complete palette. Motion shifts the
   // starting hue without clipping the ends or stretching the middle.
   bool metallic=mode>7.5;
   float shift=metallic?v*uEcho.y:0.21*v;
   float band=0.5+across+shift+0.12*sin(6.2831853*(along-phase-(metallic?0.699:0.0)));
   col=spectrum(band,sat,true);
 }else if(mode>5.5){
   float r=length(p);
   float theta=(r>0.00001?atan(p.y,p.x):0.0)/6.2831853;
   col=spectrum(theta+angle/6.2831853,sat,true);
 }else if(mode>4.5){
   float y=dot(point,vec2(-sin(uFade.y),cos(uFade.y)));
   col=spectrum(dot(p,dir)+0.5,sat*mix(1.0,clamp(y+0.5,0.0,1.0),uFade.x),false);
 }else if(mode>3.5){
   vec2 coord=vec2(dot(p,dir),dot(p,vec2(dir.y,-dir.x)));
   coord*=uEcho;
   vec4 img=texture2D(uImage,fract(coord+vec2(phase+0.5,0.5)));
   col=mix(vec3(dot(img.rgb,vec3(0.299,0.587,0.114))),img.rgb,sat);
 }
 else col=spectrum(h,sat,true);

 if(uOptions.w>0.5 && abs(src.r-src.b)>0.015)col=vec3(1.0);
 if(uOptions.w<0.0)col=min(vec3(1.0),col*(-uOptions.w-(wave?10.0:0.0)));
 gl_FragColor=vec4(src.rgb*col*mix(1.0,opacity,uOptions.y),src.a*opacity);
}
)glsl";
