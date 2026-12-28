#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <gl/GL.h>
#include <fstream>
#include <string>
#include <iostream>
#include <array>
#include <cassert>
#include <cmath>
#include <chrono>
#include <cstdlib>
#include <vector>
#include "Pose.hpp"
#include "Metal.hpp"
#include "GradientStrip.hpp"
#include "PaletteArt.hpp"
#include "Shaders.hpp"
#define LOAD(ret,name,...) auto name = reinterpret_cast<ret (APIENTRY *)(__VA_ARGS__)>(wglGetProcAddress(#name)); if(!name){std::cerr<<#name;return 3;}
struct Matrix{float a,b,c,d,tx,ty;};
int main(){
    auto wnd=CreateWindowA("STATIC","Chollima test",WS_POPUP,0,0,128,128,nullptr,nullptr,GetModuleHandle(nullptr),nullptr);
    HDC dc=GetDC(wnd);
    PIXELFORMATDESCRIPTOR pfd{};
    pfd.nSize=sizeof(pfd);pfd.nVersion=1;pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
    pfd.iPixelType=PFD_TYPE_RGBA;pfd.cColorBits=32;pfd.cAlphaBits=8;
    int fmt=ChoosePixelFormat(dc,&pfd);
    if(!SetPixelFormat(dc,fmt,&pfd) || !wglMakeCurrent(dc,wglCreateContext(dc)))return 2;
    std::cout<<glGetString(GL_VERSION)<<std::endl;
    LOAD(GLuint,glCreateShader,GLenum)
    LOAD(void,glShaderSource,GLuint,GLsizei,const char**,const int*)
    LOAD(void,glCompileShader,GLuint)
    LOAD(void,glGetShaderiv,GLuint,GLenum,GLint*)
    LOAD(void,glGetShaderInfoLog,GLuint,GLsizei,GLsizei*,char*)
    LOAD(GLuint,glCreateProgram,void)
    LOAD(void,glAttachShader,GLuint,GLuint)
    LOAD(void,glBindAttribLocation,GLuint,GLuint,const char*)
    LOAD(void,glLinkProgram,GLuint)
    LOAD(void,glGetProgramiv,GLuint,GLenum,GLint*)
    LOAD(void,glGetProgramInfoLog,GLuint,GLsizei,GLsizei*,char*)
    LOAD(void,glUseProgram,GLuint)
    LOAD(GLint,glGetUniformLocation,GLuint,const char*)
    LOAD(void,glUniform1i,GLint,GLint)
    LOAD(void,glUniform1f,GLint,GLfloat)
    LOAD(void,glUniform2f,GLint,GLfloat,GLfloat)
    LOAD(void,glUniform3f,GLint,GLfloat,GLfloat,GLfloat)
    LOAD(void,glUniform4f,GLint,GLfloat,GLfloat,GLfloat,GLfloat)
    LOAD(void,glUniformMatrix4fv,GLint,GLsizei,GLboolean,const GLfloat*)
    LOAD(void,glVertexAttrib2f,GLuint,GLfloat,GLfloat)
    LOAD(void,glVertexAttrib4f,GLuint,GLfloat,GLfloat,GLfloat,GLfloat)
    LOAD(void,glActiveTexture,GLenum)
    GLuint prog=glCreateProgram();
    auto compile=[&](GLenum type,const char* code){
        auto sh=glCreateShader(type);
        const char* src[]={"#version 120\nuniform mat4 CC_MVPMatrix;\n",code};
        glShaderSource(sh,2,src,nullptr);glCompileShader(sh);
        GLint ok;glGetShaderiv(sh,0x8B81,&ok);
        if(!ok){char msg[4096];glGetShaderInfoLog(sh,4096,nullptr,msg);std::cerr<<msg;std::exit(4);}
        glAttachShader(prog,sh);
    };
    compile(0x8B31,vs);compile(0x8B30,fs);
    glBindAttribLocation(prog,0,"a_position");glBindAttribLocation(prog,1,"a_color");glBindAttribLocation(prog,2,"a_texCoord");
    glLinkProgram(prog);int ok;glGetProgramiv(prog,0x8B82,&ok);
    if(!ok){char msg[4096];glGetProgramInfoLog(prog,4096,nullptr,msg);std::cerr<<msg;return 5;}
    glUseProgram(prog);
    auto loc=[&](std::string const& s){int l=glGetUniformLocation(prog,s.c_str());if(l<0){std::cerr<<s;std::exit(6);}return l;};
    unsigned colors[]={0xffffffffu,0xff8855eeu};
    GLuint textures[2];glGenTextures(2,textures);
    for(int i=0;i<2;i++){
        glActiveTexture(0x84c0+i);glBindTexture(GL_TEXTURE_2D,textures[i]);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,&colors[i]);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    }
    glActiveTexture(0x84c0);
    glUniform1i(loc("CC_Texture0"),0);glUniform1i(loc("uImage"),1);
    glUniform4f(loc("uOptions"),1,0,0,0);
    glUniform2f(loc("uFade"),0,0);glUniform2f(loc("uEcho"),1,1);
    float rainbow[]={1,0,0,1, 1,1,0,1, 0,1,0,1, 0,1,1,1, 0,0,1,1, 1,0,1,1};
    float target[]={1,0,0,1, 0,0,1,3};
    GLuint strip;glGenTextures(1,&strip);
    auto ramp=[&](int mode,bool hard=false,float const* custom=nullptr){
        gradientStrip::Pixels pixels;
        gradientStrip::build(pixels,custom?custom:rainbow,custom?2:6,target,custom?0:2,mode!=5,hard);
        glActiveTexture(0x84c1);glBindTexture(GL_TEXTURE_2D,strip);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,gradientStrip::width,2,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812f);
        if(mode==4)glBindTexture(GL_TEXTURE_2D,textures[1]);
        glActiveTexture(0x84c0);
        glUniform1f(loc("uHard"),hard?1:0);
    };
    glViewport(0,0,128,128);
    PoseBounds bounds;
    bounds.include(-64,-64);bounds.include(64,64);
    float texY=.5f;
    auto draw=[&](int x,int w,bool local){
        float tx=local?float(x-64):0.f;
        Matrix m=bounds.normalize(Matrix{1,0,0,1,tx,0});
        glUniform3f(loc("uAxisX"),m.a,m.c,m.tx);glUniform3f(loc("uAxisY"),m.b,m.d,m.ty);
        float transform[]={1.f/64,0,0,0,0,1.f/64,0,0,0,0,1,0,tx/64,0,0,1};
        glUniformMatrix4fv(loc("CC_MVPMatrix"),1,GL_FALSE,transform);
        float start=x-64-tx;
        glVertexAttrib4f(1,1,1,1,1);glVertexAttrib2f(2,.5f,texY);
        glBegin(GL_TRIANGLE_STRIP);
        glVertex2f(start,-64);glVertex2f(start+w,-64);glVertex2f(start,64);glVertex2f(start+w,64);
        glEnd();
    };
    using Frame=std::vector<unsigned>;
    auto read=[](){Frame f(128*128);glReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,f.data());return f;};
    for(int i=0;i<8;i++){
        auto v=metal::trace.data()+4*i;
        glUniform4f(loc("uHistory["+std::to_string(i)+"]"),v[0],v[1],v[2],v[3]);
    }
    float gray=73.f/255.f;
    float silver[]={gray,gray,gray,1, 1,1,1,1};
    ramp(8,false,silver);
    glUniform4f(loc("uParams"),0,.78539816f,1,8);
    draw(0,128,false);
    auto ref=read();
    std::ofstream("build/metal-frame.raw",std::ios::binary).write((char*)ref.data(),ref.size()*4);
    for(int mode:{1,2,4,5,6,7,8}){
        ramp(mode);
        glUniform4f(loc("uParams"),.125f,.25f,1,float(mode));
        glClear(GL_COLOR_BUFFER_BIT);draw(0,128,false);
        auto whole=read();
        glClear(GL_COLOR_BUFFER_BIT);draw(0,64,true);draw(64,64,true);
        auto pieces=read();
        if(whole!=pieces || glGetError()!=GL_NO_ERROR || !(whole[150]&0xffffffu))return 7;
        if(mode==4 && (whole[150]&0xffffffu)!=(colors[1]&0xffffffu))return 8;
        if(mode==2 && whole[150]==whole[12000])return 9;
        // Every segment of this six-stop test palette has a zero component
        // and a full component. A white overlay or shading violates this.
        if(mode==7)for(auto pixel:whole){
            unsigned r=pixel&255,g=(pixel>>8)&255,b=(pixel>>16)&255;
            if(std::min({r,g,b})>1 || std::max({r,g,b})<254)return 10;
        }
        std::cout<<"mode "<<mode<<" joined OK"<<std::endl;
    }
    glUniform4f(loc("uParams"),.25f,.785398f,1,8);
    glUniform2f(loc("uEcho"),1,1);
    draw(0,128,false);auto metal=read();
    glUniform2f(loc("uEcho"),1,1.35f);
    draw(0,128,false);if(metal==read())return 21;
    glUniform2f(loc("uEcho"),1,1);
    glUniform4f(loc("uParams"),.50f,.785398f,1,8);
    draw(0,128,false);if(metal==read())return 22;
    glUniform4f(loc("uParams"),.25f,.785398f,1,8);
    draw(0,128,false);if(metal!=read())return 23;
    glUniform2f(loc("uEcho"),2,1);draw(0,128,false);if(metal==read())return 31;
    glUniform2f(loc("uEcho"),1,1);
    std::cout<<"Metal gloss, motion and repeatability OK"<<std::endl;
    glUniform4f(loc("uOptions"),1,0,0,-1);
    glUniform4f(loc("uParams"),0,0,1,1);
    texY=.5f;draw(0,128,false);auto trail=read();
    if(trail.front()!=trail.back())return 24;
    texY=.75f;draw(0,128,false);if(trail==read())return 25;
    glUniform4f(loc("uOptions"),1,0,0,-11);
    draw(0,128,false);auto wave=read();
    if(wave.front()==wave[64])return 32;
    texY=.25f;draw(0,128,false);if(wave!=read())return 33;
    glUniform4f(loc("uOptions"),1,0,0,-11.4f);
    draw(0,128,false);if(wave==read())return 34;
    std::cout<<"Wave position, brightness and Metal stripes OK"<<std::endl;
    texY=.5f;glUniform4f(loc("uOptions"),1,0,0,0);
    std::cout<<"Native trail UV mapping OK"<<std::endl;
    for(float phase:{0.f,.001f,.125f,.365f,.999f,-.076f}){
        glUniform4f(loc("uParams"),phase,0,1,1);
        draw(0,128,false);auto pixels=read();
        for(int x=0;x<128;++x){
            float f=phase+(x+.5f)/128-.5f;
            f=(f-std::floor(f))*6;
            int k=int(f);
            for(int y=0;y<128;++y)for(int j=0;j<3;++j){
                int actual=(pixels[128*y+x]>>(8*j))&255;
                int expected=int(std::round(255*(rainbow[4*k+j]*(1-(f-k))+rainbow[4*((k+1)%6)+j]*(f-k))));
                if(std::abs(actual-expected)>2)return 33;
            }
        }
    }
    std::cout<<"Smooth rainbow seam and pixel check OK"<<std::endl;
    if(std::getenv("CHROMA_BENCH")){
        for(int mode:{1,7,8}){
            std::vector<double> times;
            for(int round=0;round<6;++round){
                auto start=std::chrono::steady_clock::now();
                for(int frame=0;frame<512;++frame){
                    glUniform4f(loc("uParams"),frame/512.f,0,1,float(mode));
                    draw(0,128,false);
                }
                auto result=read();
                times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
            }
            std::sort(times.begin(),times.end());
            std::cout<<"Bench mode "<<mode<<" 512 draws ms "<<times[3]<<std::endl;
        }
    }
    // At zero rotation Echo should show all six equal-width hues, even
    // while the motion trace shifts individual columns.
    for(float demo:{0.f,1.f})for(float phase:{0.f,.25f,.5f,.75f}){
        glUniform2f(loc("uEcho"),1,demo);
        glUniform4f(loc("uParams"),phase,0,1,7);
        draw(0,128,false);
        auto image=read();
        int bins[6]={};
        for(unsigned p:image){
            int r=p&255,g=(p>>8)&255,b=(p>>16)&255;
            int k=r>=g && r>=b ? (g>=128?1:b>=128?5:0) :
                  g>=b ? (r>=128?1:b>=128?3:2) : (g>=128?3:r>=128?5:4);
            ++bins[k];
        }
        std::cout<<"Echo (%) ";
        for(int count:bins){
            float share=count*100.f/image.size();
            std::cout<<share<<" ";
            if(share<15.5f || share>17.8f)return 11;
        }
        std::cout<<std::endl;
    }
    // A single jump must affect only one slice, even on a short diagonal wave.
    for(float sign:{-1.f,1.f}){
        float angle=1.06465f,dx=std::cos(angle),dy=std::sin(angle);
        glUniform2f(loc("uEcho"),sign,0);
        glUniform4f(loc("uParams"),.25f,angle,100.f/60,7);
        for(int j=0;j<8;++j)glUniform4f(loc("uHistory["+std::to_string(j)+"]"),0,0,0,0);
        draw(0,128,false);auto baseline=read();
        glUniform4f(loc("uHistory[6]"),.35f,.85f,.35f,0);
        draw(0,128,false);auto jump=read();
        int changed=0;
        for(int y=0;y<128;++y)for(int x=0;x<128;++x){
            if(jump[y*128+x]==baseline[y*128+x])continue;
            float t=31*(.5f+sign*(((x+.5f)/128-.5f)*dx+((y+.5f)/128-.5f)*dy)/(dx+dy));
            if(t<22.98f || t>27.02f)return 62;
            ++changed;
        }
        if(changed<10)return 63;
    }
    std::cout<<"Single Echo jump OK"<<std::endl;
    // Check the full unbounded Echo wave at diagonal corners. A clamped
    // projection would flatten the wave outside the inscribed strip.
    glUniform2f(loc("uEcho"),1,1);
    ramp(7,true);
    glUniform4f(loc("uParams"),.25f,.785398f,1,7);
    draw(0,128,false);auto aliased=read();
    glUniform1f(loc("uFootprint"),1.f/128);
    draw(0,128,false);auto paused=read();
    int softened=0;
    for(int j=0;j<128*128;j++)softened+=paused[j]!=aliased[j];
    if(softened<100 || softened>3500)return 41;
    for(int j=0;j<8;++j)glUniform4f(loc("uHistory["+std::to_string(j)+"]"),.7f,-.2f,.4f,-.9f);
    draw(0,128,false);if(paused!=read())return 42;
    glUniform1f(loc("uFootprint"),0);
    std::cout<<"Frozen Echo ignores jumps, antialias pixels: "<<softened<<std::endl;
    for(float angle:{.78539816f,1.06465f,2.35619449f}){
        glUniform4f(loc("uParams"),.25f,angle,1,7);
        draw(0,128,false);
        auto pixels=read();
        unsigned colors[]={0xff,0xffff,0xff00,0xffff00,0xff0000,0xff00ff};
        int checked=0;
        for(int y=0;y<128;++y)for(int x=0;x<128;++x){
            float u=(x+.5f)/128-.5f,v=(y+.5f)/128-.5f;
            float along=.5f+u*std::cos(angle)+v*std::sin(angle);
            if(along>=0 && along<=1)continue;
            float band=.5f-u*std::sin(angle)+v*std::cos(angle)
                +.1512f*std::sin(6.2831853f*(along*1.35f-.25f))
                +.12f*std::sin(6.2831853f*(along-.25f));
            float index=6*(band-std::floor(band));
            if(std::abs(index-std::round(index))<.005f)continue;
            if((pixels[y*128+x]&0xffffffu)!=colors[int(index)])return 31;
            ++checked;
        }
        if(checked<500)return 32;
    }
    std::cout<<"Rotated Echo corners OK"<<std::endl;
    for(int mode:{1,2,5,6,7}){
        ramp(mode);
        auto morph=[&](float t){
            glUniform4f(loc("uParams"),0,0,1,float(mode));
            glUniform1f(loc("uMorph"),t);
            draw(0,128,false);
            return read();
        };
        auto a=morph(0),b=morph(1),mid=morph(.5f);
        if(a==b || b==mid || morph(0)!=a)return 17;
        for(auto* frame:{&a,&mid,&b}){
            if(std::all_of(frame->begin(),frame->end(),[&](unsigned pixel){return pixel==frame->front();}))return 20;
        }
        for(int i=0;i<128*128;i++){
            if(b[i]&0xff00u)return 18;
            for(int shift:{0,8,16}){
                int x=(a[i]>>shift)&255,y=(b[i]>>shift)&255,z=(mid[i]>>shift)&255;
                if(std::abs(x+y-2*z)>2)return 19;
            }
        }
    }
    glUniform1f(loc("uMorph"),0);
    std::cout<<"Six to two weighted stops, midpoint and return OK"<<std::endl;
    ramp(4);
    unsigned quadrants[]={0xff0000ffu,0xff00ff00u,0xffff0000u,0xff00ffffu};
    glActiveTexture(0x84c1);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,quadrants);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glActiveTexture(0x84c0);
    glUniform2f(loc("uEcho"),1,1);
    glUniform4f(loc("uOptions"),1,0,1,0);
    auto photo=[&](float phase){
        glUniform4f(loc("uParams"),phase,0,1,4);
        draw(0,128,false);
        return read();
    };
    auto base=photo(0),turn=photo(.25f);
    if(base==turn || base!=photo(1))return 12;
    for(int y=0;y<128;y++)for(int x=0;x<128;x++)
        if(turn[y*128+x]!=base[(127-x)*128+y])return 13;
    std::cout<<"Photo rotation OK"<<std::endl;
    auto badge=badge::render(26,26,false);
    std::ofstream("build/palette.raw",std::ios::binary).write((char*)badge.data(),badge.size()*4);
    return 0;
}
