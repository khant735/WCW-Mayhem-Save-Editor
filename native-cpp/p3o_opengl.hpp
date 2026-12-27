#pragma once
#include <GL/gl.h>
#include "p3o_gpu_scene.hpp"
#include "p3o_gl_shaders.hpp"
namespace mayhem {
class OpenGLP3OPreview{
 HWND window{};HDC dc{};HGLRC rc{};std::string name;
 GLuint model{},display{},vao{},buffers[4]{},fbo{},colour{},depth{},msFbo{},msColour{};
 RenderSize internal{};unsigned sampleCount=0;bool syncActual=false;
 // The Windows SDK exposes OpenGL 1.1; all modern entry points are loaded
 // per-context from WGL. Define only the small subset we use.
#define GL_FN(X) \
 X(GLuint,CreateShader,(GLenum)) X(void,ShaderSource,(GLuint,GLsizei,const char* const*,const GLint*)) \
 X(void,CompileShader,(GLuint)) X(void,GetShaderiv,(GLuint,GLenum,GLint*)) X(void,GetShaderInfoLog,(GLuint,GLsizei,GLsizei*,char*)) X(void,DeleteShader,(GLuint)) \
 X(GLuint,CreateProgram,()) X(void,AttachShader,(GLuint,GLuint)) X(void,LinkProgram,(GLuint)) X(void,GetProgramiv,(GLuint,GLenum,GLint*)) X(void,GetProgramInfoLog,(GLuint,GLsizei,GLsizei*,char*)) X(void,DeleteProgram,(GLuint)) X(void,UseProgram,(GLuint)) \
 X(void,GenVertexArrays,(GLsizei,GLuint*)) X(void,BindVertexArray,(GLuint)) X(void,DeleteVertexArrays,(GLsizei,const GLuint*)) \
 X(void,GenBuffers,(GLsizei,GLuint*)) X(void,BindBuffer,(GLenum,GLuint)) X(void,BufferData,(GLenum,ptrdiff_t,const void*,GLenum)) X(void,BindBufferBase,(GLenum,GLuint,GLuint)) X(void,DeleteBuffers,(GLsizei,const GLuint*)) \
 X(void,EnableVertexAttribArray,(GLuint)) X(void,VertexAttribPointer,(GLuint,GLint,GLenum,GLboolean,GLsizei,const void*)) X(void,VertexAttribIPointer,(GLuint,GLint,GLenum,GLsizei,const void*)) \
 X(void,GenFramebuffers,(GLsizei,GLuint*)) X(void,BindFramebuffer,(GLenum,GLuint)) X(void,FramebufferTexture2D,(GLenum,GLenum,GLenum,GLuint,GLint)) X(GLenum,CheckFramebufferStatus,(GLenum)) X(void,DeleteFramebuffers,(GLsizei,const GLuint*)) \
 X(void,GenRenderbuffers,(GLsizei,GLuint*)) X(void,BindRenderbuffer,(GLenum,GLuint)) X(void,RenderbufferStorage,(GLenum,GLenum,GLsizei,GLsizei)) X(void,RenderbufferStorageMultisample,(GLenum,GLsizei,GLenum,GLsizei,GLsizei)) X(void,BlitFramebuffer,(GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLbitfield,GLenum)) X(void,FramebufferRenderbuffer,(GLenum,GLenum,GLenum,GLuint)) X(void,DeleteRenderbuffers,(GLsizei,const GLuint*)) X(void,ActiveTexture,(GLenum))
#define DECL(ret,n,args) using Fn##n=ret(APIENTRY*)args;Fn##n n{};
 GL_FN(DECL)
#undef DECL
 static constexpr GLenum vertexShader=0x8B31,fragmentShader=0x8B30,compileStatus=0x8B81,linkStatus=0x8B82,
 arrayBuffer=0x8892,ssbo=0x90D2,ubo=0x8A11,streamDraw=0x88E0,framebuffer=0x8D40,renderbuffer=0x8D41,
 colorAttachment=0x8CE0,depthAttachment=0x8D00,complete=0x8CD5,rgba8=0x8058,depth24=0x81A6,texture0=0x84C0;
 static PROC proc(const char* n){PROC p=wglGetProcAddress(n);auto v=reinterpret_cast<uintptr_t>(p);if(!p||v<=3||v==uintptr_t(-1))return nullptr;return p;}
 static void check(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
 GLuint shader(GLenum stage,const char* s){auto id=CreateShader(stage);check(id!=0,"Create OpenGL shader");ShaderSource(id,1,&s,nullptr);CompileShader(id);GLint ok=0;GetShaderiv(id,compileStatus,&ok);if(!ok){char log[2048]{};GetShaderInfoLog(id,sizeof(log),nullptr,log);DeleteShader(id);throw std::runtime_error(std::string("OpenGL shader: ")+log);}return id;}
 GLuint program(const char* vs,const char* fs){GLuint v=0,f=0,p=0;try{v=shader(vertexShader,vs);f=shader(fragmentShader,fs);p=CreateProgram();check(p!=0,"Create OpenGL program");AttachShader(p,v);AttachShader(p,f);LinkProgram(p);GLint ok=0;GetProgramiv(p,linkStatus,&ok);if(!ok){char log[2048]{};GetProgramInfoLog(p,sizeof(log),nullptr,log);throw std::runtime_error(std::string("OpenGL link: ")+log);}}catch(...){if(p)DeleteProgram(p);if(v)DeleteShader(v);if(f)DeleteShader(f);throw;}DeleteShader(v);DeleteShader(f);return p;}
 void init(){
  dc=GetDC(window);check(dc!=nullptr,"Get OpenGL DC");
  PIXELFORMATDESCRIPTOR p{};p.nSize=sizeof(p);p.nVersion=1;p.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;p.iPixelType=PFD_TYPE_RGBA;p.cColorBits=32;p.cDepthBits=24;p.iLayerType=PFD_MAIN_PLANE;
  int pf=ChoosePixelFormat(dc,&p);check(pf&&SetPixelFormat(dc,pf,&p),"Set OpenGL pixel format");
  rc=wglCreateContext(dc);check(rc&&wglMakeCurrent(dc,rc),"Create WGL bootstrap context");
  using CreateContext=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
  auto create=reinterpret_cast<CreateContext>(proc("wglCreateContextAttribsARB"));check(create!=nullptr,"OpenGL 4.5 context extension unavailable");
  const int attrs[]={0x2091,4,0x2092,5,0x9126,1,0};auto modern=create(dc,nullptr,attrs);check(modern!=nullptr,"OpenGL 4.5 core context unavailable");
  wglMakeCurrent(nullptr,nullptr);wglDeleteContext(rc);rc=modern;check(wglMakeCurrent(dc,rc),"Activate OpenGL 4.5");
#define LOAD(ret,n,args) n=reinterpret_cast<Fn##n>(proc("gl" #n));check(n!=nullptr,"Missing OpenGL gl" #n);
  GL_FN(LOAD)
#undef LOAD
  const auto* gpu=glGetString(GL_RENDERER);name=gpu?reinterpret_cast<const char*>(gpu):"Unknown device";
  using SwapInterval=BOOL(WINAPI*)(int);auto interval=reinterpret_cast<SwapInterval>(proc("wglSwapIntervalEXT"));if(interval)syncActual=interval(1)!=FALSE;
  model=program(glsource::modelVS,glsource::modelFS);display=program(glsource::displayVS,glsource::displayFS);
  GenVertexArrays(1,&vao);BindVertexArray(vao);GenBuffers(4,buffers);BindBuffer(arrayBuffer,buffers[0]);
  VertexAttribPointer(0,3,GL_FLOAT,FALSE,32,reinterpret_cast<void*>(0));VertexAttribPointer(1,2,GL_FLOAT,FALSE,32,reinterpret_cast<void*>(12));VertexAttribPointer(2,1,GL_FLOAT,FALSE,32,reinterpret_cast<void*>(20));VertexAttribIPointer(3,1,GL_UNSIGNED_INT,32,reinterpret_cast<void*>(24));VertexAttribPointer(4,1,GL_FLOAT,FALSE,32,reinterpret_cast<void*>(28));for(unsigned i=0;i<5;i++)EnableVertexAttribArray(i);
  GenFramebuffers(1,&fbo);GenFramebuffers(1,&msFbo);glGenTextures(1,&colour);GenRenderbuffers(1,&depth);GenRenderbuffers(1,&msColour);
  check(glGetError()==GL_NO_ERROR,"OpenGL initialization failed");
 }
 RenderPlan configure(RenderPlan p){
  GLint t=0,r=0,s=0;glGetIntegerv(GL_MAX_TEXTURE_SIZE,&t);glGetIntegerv(0x84E8,&r);glGetIntegerv(0x8D57,&s);
  unsigned limit=unsigned(std::max(1,std::min(t,r))),mask=1;for(unsigned n:{2u,4u,8u})if(n<=unsigned(std::max(0,s)))mask|=n;
  p=constrainRender(p,{limit,limit},defaultGpuTargetBudget,mask);
  if(p.internal==internal&&p.samples==sampleCount)return p;
  glFinish();internal=p.internal;sampleCount=p.samples;auto w=internal.w,h=internal.h;
  BindFramebuffer(framebuffer,fbo);glBindTexture(GL_TEXTURE_2D,colour);
  glTexImage2D(GL_TEXTURE_2D,0,rgba8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  FramebufferTexture2D(framebuffer,colorAttachment,GL_TEXTURE_2D,colour,0);
  FramebufferRenderbuffer(framebuffer,depthAttachment,renderbuffer,0);
  if(sampleCount>1){
   check(CheckFramebufferStatus(framebuffer)==complete,"OpenGL resolve framebuffer incomplete");
   BindFramebuffer(framebuffer,msFbo);BindRenderbuffer(renderbuffer,msColour);
   RenderbufferStorageMultisample(renderbuffer,sampleCount,rgba8,w,h);FramebufferRenderbuffer(framebuffer,colorAttachment,renderbuffer,msColour);
   BindRenderbuffer(renderbuffer,depth);RenderbufferStorageMultisample(renderbuffer,sampleCount,depth24,w,h);
  }else{BindRenderbuffer(renderbuffer,msColour);RenderbufferStorage(renderbuffer,rgba8,1,1);BindRenderbuffer(renderbuffer,depth);RenderbufferStorage(renderbuffer,depth24,w,h);}
  FramebufferRenderbuffer(framebuffer,depthAttachment,renderbuffer,depth);
  check(CheckFramebufferStatus(framebuffer)==complete&&glGetError()==GL_NO_ERROR,"OpenGL model framebuffer allocation failed");
  BindFramebuffer(framebuffer,0);return p;
 }
 void cleanup()noexcept{
  if(rc){if(wglMakeCurrent(dc,rc)){if(model&&DeleteProgram)DeleteProgram(model);if(display&&DeleteProgram)DeleteProgram(display);if(vao&&DeleteVertexArrays)DeleteVertexArrays(1,&vao);if(buffers[0]&&DeleteBuffers)DeleteBuffers(4,buffers);if(fbo&&DeleteFramebuffers)DeleteFramebuffers(1,&fbo);if(msFbo&&DeleteFramebuffers)DeleteFramebuffers(1,&msFbo);if(msColour&&DeleteRenderbuffers)DeleteRenderbuffers(1,&msColour);if(depth&&DeleteRenderbuffers)DeleteRenderbuffers(1,&depth);if(colour)glDeleteTextures(1,&colour);}wglMakeCurrent(nullptr,nullptr);wglDeleteContext(rc);}
  if(dc)ReleaseDC(window,dc);
 }
 void upload(GLenum target,GLuint id,const void* data,size_t size){BindBuffer(target,id);BufferData(target,ptrdiff_t(size),data,streamDraw);}
public:
 explicit OpenGLP3OPreview(HWND h):window(h){try{init();}catch(...){cleanup();throw;}}
 ~OpenGLP3OPreview(){cleanup();}
 std::string deviceName()const{return name;}
 bool vsyncEnabled()const{return syncActual;}
 RenderPlan draw(const GpuP3OScene& g,unsigned filter,RenderPlan p,bool vsync){
  unsigned w=p.output.w,h=p.output.h;
  check(wglMakeCurrent(dc,rc),"Activate OpenGL preview");p=configure(p);BindVertexArray(vao);
  using SwapInterval=BOOL(WINAPI*)(int);auto interval=reinterpret_cast<SwapInterval>(proc("wglSwapIntervalEXT"));if(interval&&vsync!=syncActual&&interval(vsync?1:0))syncActual=vsync;
  upload(arrayBuffer,buffers[0],g.vertices.data(),g.vertices.size()*sizeof(GpuP3OVertex));
  upload(ssbo,buffers[1],g.materials.data(),g.materials.size()*sizeof(GpuP3OMaterial));BindBufferBase(ssbo,0,buffers[1]);
  upload(ssbo,buffers[2],g.texels.data(),g.texels.size()*4);BindBufferBase(ssbo,1,buffers[2]);
  upload(ubo,buffers[3],&g.options,16);BindBufferBase(ubo,2,buffers[3]);
  BindFramebuffer(framebuffer,sampleCount>1?msFbo:fbo);glViewport(0,0,internal.w,internal.h);if(sampleCount>1)glEnable(0x809D);else glDisable(0x809D);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glDepthMask(TRUE);glClearDepth(1);float bg=g.darkBackground?0.f:24.f/255;glClearColor(bg,bg,bg,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  if(g.lines){glDisable(GL_DEPTH_TEST);glDepthMask(FALSE);}else{glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);}UseProgram(model);glDrawArrays(g.lines?GL_LINES:GL_TRIANGLES,0,GLsizei(g.vertices.size()));
  if(sampleCount>1){BindFramebuffer(0x8CA8,msFbo);BindFramebuffer(0x8CA9,fbo);BlitFramebuffer(0,0,internal.w,internal.h,0,0,internal.w,internal.h,GL_COLOR_BUFFER_BIT,GL_NEAREST);}
  BindFramebuffer(framebuffer,0);glViewport(0,0,w,h);glDisable(GL_DEPTH_TEST);glDepthMask(FALSE);glClear(GL_COLOR_BUFFER_BIT);UseProgram(display);ActiveTexture(texture0);glBindTexture(GL_TEXTURE_2D,colour);
  RenderDisplayOptions opts{filter,uint32_t(p.fxaa),g.bloom,0};upload(ubo,buffers[3],&opts,16);BindBufferBase(ubo,2,buffers[3]);glDrawArrays(GL_TRIANGLES,0,3);
  check(glGetError()==GL_NO_ERROR,"OpenGL draw failed");check(SwapBuffers(dc)!=FALSE,"Present OpenGL preview");return p;
 }
#undef GL_FN
};
}
