/* repro_egl.c -- minimal EGL surfaceless + GLES2 repro of the BFH backend seam:
 * texture made by glTexImage2D(...,calloc) + FBO + 16-bit depth renderbuffer
 * SHARED between two targets, then glClear + 3 big triangles with the same
 * VS_TV/FS_TV that bfh_gl.c uses.
 *
 * Variants (env):
 *   R_NODEPTH=1     no depth attachment
 *   R_SHARED=1      two RTs sharing one depth renderbuffer (default 1)
 *   R_NULLTEX=1     glTexImage2D(...,NULL) instead of a calloc buffer
 *   R_Z=<-1|0|0.5>  clip z for the triangles (default -1)
 *   R_NOTEXPARAM=1  skip tex_params()
 *   R_REUSE=1       reuse the same FBO for both targets (re-attach) - default
 *                   separate FBOs per target when R_REUSE=0
 *   R_STRIDE=112    vertex stride
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stddef.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>

static int env_on(const char *n){ const char *e = getenv(n); return e && *e && *e != '0'; }
static int env_int(const char *n, int d){ const char *e = getenv(n); return (e && *e) ? atoi(e) : d; }

typedef struct { float x,y,z,w; float r,g,b,a; float spec[4]; float t[4][4]; } TVert;

static const char *VS_TV =
"attribute vec4 a_pos;\n"
"attribute vec4 a_col;\n"
"attribute vec4 a_t0;\n"
"uniform int u_tp;\n"
"uniform int u_vflip;\n"
"varying vec4 v_col;\n"
"varying vec4 v_t0;\n"
"void main(){\n"
"  v_col = a_col;\n"
"  vec4 t = a_t0;\n"
"  if (u_tp == 2) { float w = (a_t0.w != 0.0) ? a_t0.w : 1.0; t = vec4(a_t0.xy / w, a_t0.z / w, 1.0); }\n"
"  else if (u_tp == 1) { float z = (a_t0.z != 0.0) ? a_t0.z : 1.0; t = vec4(a_t0.xy / z, a_t0.z, a_t0.w); }\n"
"  if (u_vflip == 1) t.y = 1.0 - t.y;\n"
"  v_t0 = t;\n"
"  gl_Position = a_pos;\n"
"}\n";
static const char *FS_TV =
"precision mediump float;\n"
"varying vec4 v_col;\n"
"varying vec4 v_t0;\n"
"uniform sampler2D u_tex;\n"
"uniform int u_hastex;\n"
"uniform int u_atest;\n"
"uniform float u_aref;\n"
"void main(){\n"
"  vec4 c = v_col;\n"
"  if (u_hastex == 1) c *= texture2D(u_tex, v_t0.xy);\n"
"  if (u_atest == 1 && c.a < u_aref) discard;\n"
"  gl_FragColor = c;\n"
"}\n";

static GLuint mk_prog(int *ok){
    GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER);
    GLint st = 0; char log[1024];
    glShaderSource(v,1,&VS_TV,0); glCompileShader(v); glGetShaderiv(v,GL_COMPILE_STATUS,&st);
    if(!st){ glGetShaderInfoLog(v,sizeof log,0,log); printf("VS fail: %s\n",log); *ok=0; return 0; }
    glShaderSource(f,1,&FS_TV,0); glCompileShader(f); glGetShaderiv(f,GL_COMPILE_STATUS,&st);
    if(!st){ glGetShaderInfoLog(f,sizeof log,0,log); printf("FS fail: %s\n",log); *ok=0; return 0; }
    GLuint p = glCreateProgram(); glAttachShader(p,v); glAttachShader(p,f);
    glBindAttribLocation(p,0,"a_pos"); glBindAttribLocation(p,1,"a_col"); glBindAttribLocation(p,2,"a_t0");
    glLinkProgram(p); glGetProgramiv(p,GL_LINK_STATUS,&st);
    if(!st){ glGetProgramInfoLog(p,sizeof log,0,log); printf("link fail: %s\n",log); *ok=0; return 0; }
    *ok=1; return p;
}

static void stats(const char *tag, unsigned w, unsigned h){
    unsigned char *px = malloc((size_t)w*h*4);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glReadPixels(0,0,(GLsizei)w,(GLsizei)h,GL_RGBA,GL_UNSIGNED_BYTE,px);
    GLenum e = glGetError();
    /* distinct colours + bbox of non-first-colour */
    unsigned *seen = calloc(1u<<20,sizeof(unsigned));
    int distinct = 0, ink = 0; long sx=0,sy=0,sz=0;
    unsigned c0 = px[0]|(px[1]<<8)|(px[2]<<16)|(px[3]<<24);
    int x0=0x7fffffff,x1=-1,y0=0x7fffffff,y1=-1;
    for (unsigned y=0;y<h;y++) for (unsigned x=0;x<w;x++){
        unsigned char *p = px + ((size_t)y*w+x)*4;
        unsigned c = p[0]|(p[1]<<8)|(p[2]<<16)|(p[3]<<24);
        unsigned idx = (c*2654435761u) & ((1u<<20)-1);
        int dup=0; for(int k=0;k<8 && !dup;k++){ unsigned j=(idx+k)&((1u<<20)-1); if(!seen[j]){seen[j]=c+1; distinct++; break;} if(seen[j]==c+1) dup=1; }
        if (c != c0){ ink++; sx+=p[0]; sy+=p[1]; sz+=p[2];
            if((int)x<x0)x0=x; if((int)x>x1)x1=x; if((int)y<y0)y0=y; if((int)y>y1)y1=y; }
    }
    printf("[repro] %-10s px0=(%d,%d,%d,%d) distinct=%d ink=%d/%u hits bbox=[%d,%d..%d,%d] mean=(%ld,%ld,%ld) err=0x%x\n",
           tag, px[0],px[1],px[2],px[3], distinct, ink, w*h, x0,y0,x1,y1, ink?sx/ink:0, ink?sy/ink:0, ink?sz/ink:0, (unsigned)e);
    free(seen); free(px);
}

int main(void){
    setvbuf(stdout,NULL,_IONBF,0);
    const unsigned W = 1280, H = 720;
    int shared = env_int("R_SHARED", 1), nodepth = env_on("R_NODEPTH");
    int nulltex = env_on("R_NULLTEX");
    float rz = (float)atof(getenv("R_Z") ? getenv("R_Z") : "-1");
    int stride = env_int("R_STRIDE", (int)sizeof(TVert));

    PFNEGLGETPLATFORMDISPLAYEXTPROC getpd =
        (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
    EGLDisplay dpy = getpd ? getpd(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, 0) : 0;
    if (dpy == EGL_NO_DISPLAY) { printf("no display\n"); return 1; }
    EGLint maj, min;
    if (!eglInitialize(dpy,&maj,&min)) { printf("eglInitialize fail\n"); return 1; }
    eglBindAPI(EGL_OPENGL_ES_API);
    const EGLint cfg_attr[] = { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,
        EGL_DEPTH_SIZE,24,EGL_STENCIL_SIZE,8, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_NONE };
    EGLConfig cfg; EGLint n=0;
    if(!eglChooseConfig(dpy,cfg_attr,&cfg,1,&n) || n<1){ printf("no config\n"); return 1; }
    const EGLint ctx_attr[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
    EGLContext ctx = eglCreateContext(dpy,cfg,EGL_NO_CONTEXT,ctx_attr);
    if(!eglMakeCurrent(dpy,EGL_NO_SURFACE,EGL_NO_SURFACE,ctx)){ printf("makeCurrent fail\n"); return 1; }
    printf("[repro] %s | %s | %s\n", glGetString(GL_VENDOR), glGetString(GL_RENDERER), glGetString(GL_VERSION));

    int ok=0; GLuint prog = mk_prog(&ok);
    if(!ok) return 1;
    GLint a_pos = glGetAttribLocation(prog,"a_pos"), a_col = glGetAttribLocation(prog,"a_col"),
          a_t0 = glGetAttribLocation(prog,"a_t0");
    GLint u_tex = glGetUniformLocation(prog,"u_tex"), u_hastex = glGetUniformLocation(prog,"u_hastex"),
          u_atest = glGetUniformLocation(prog,"u_atest"), u_aref = glGetUniformLocation(prog,"u_aref"),
          u_tp = glGetUniformLocation(prog,"u_tp"), u_vflip = glGetUniformLocation(prog,"u_vflip");
    printf("[repro] posloc=%d colloc=%d t0loc=%d\n", a_pos, a_col, a_t0);

    GLuint vbo=0; glGenBuffers(1,&vbo);

    int reuse = env_int("R_REUSE", 0);
    GLuint tex[2], fbo[2];
    GLuint drb=0;
    for (int i=0;i<2;i++){
        glGenTextures(1,&tex[i]);
        glBindTexture(GL_TEXTURE_2D,tex[i]);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1);
        if (nulltex){
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,(GLsizei)W,(GLsizei)H,0,GL_RGBA,GL_UNSIGNED_BYTE,0);
        } else {
            unsigned char *zero = calloc((size_t)W*H,4);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,(GLsizei)W,(GLsizei)H,0,GL_RGBA,GL_UNSIGNED_BYTE,zero);
            free(zero);
        }
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glGenFramebuffers(1,&fbo[i]);
        if (reuse) fbo[i] = 0; /* filled below with one shared fbo */
    }
    GLuint sharedfbo = 0;
    if (reuse) glGenFramebuffers(1,&sharedfbo);
    if (!nodepth){
        glGenRenderbuffers(1,&drb);
        glBindRenderbuffer(GL_RENDERBUFFER,drb);
        glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT16,(GLsizei)W,(GLsizei)H);
    }
    for (int i=0;i<2;i++){
        if (reuse) fbo[i] = sharedfbo;
        glBindFramebuffer(GL_FRAMEBUFFER,fbo[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[i],0);
        if (!nodepth) glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,drb);
        GLenum st = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        printf("[repro] fbo[%d]=%u status=0x%x\n", i, fbo[i], (unsigned)st);
        if (st != GL_FRAMEBUFFER_COMPLETE) return 1;
    }
    printf("[repro] shared=%d nodepth=%d nulltex=%d z=%.2f stride=%d\n", shared,nodepth,nulltex,rz,stride);

    /* 3 big triangles covering the whole target, in clip space, distinct verts */
    TVert tv[3];
    memset(tv,0,sizeof tv);
    tv[0].x=-1; tv[0].y=-1; tv[0].z=rz; tv[0].w=1; tv[0].r=1; tv[0].g=0; tv[0].b=0; tv[0].a=1;
    tv[1].x= 3; tv[1].y=-1; tv[1].z=rz; tv[1].w=1; tv[1].r=1; tv[1].g=0; tv[1].b=0; tv[1].a=1;
    tv[2].x=-1; tv[2].y= 3; tv[2].z=rz; tv[2].w=1; tv[2].r=1; tv[2].g=0; tv[2].b=0; tv[2].a=1;

    for (int i=0;i<2;i++){
        if (reuse) fbo[i] = sharedfbo;
        glBindFramebuffer(GL_FRAMEBUFFER,fbo[i]);
        glViewport(0,0,(GLsizei)W,(GLsizei)H);
        glDisable(GL_SCISSOR_TEST);
        glClearColor(0,0,1,1);
        glClearDepthf(1.0f);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        GLenum e = glGetError();
        printf("[repro] rt%d clear err=0x%x\n", i, (unsigned)e);
        stats("afterclear",W,H);

        glUseProgram(prog);
        glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,(GLsizeiptr)(3*stride),tv,GL_STREAM_DRAW);
        glEnableVertexAttribArray((GLuint)a_pos);
        glVertexAttribPointer((GLuint)a_pos,4,GL_FLOAT,GL_FALSE,stride,(const void*)offsetof(TVert,x));
        glEnableVertexAttribArray((GLuint)a_col);
        glVertexAttribPointer((GLuint)a_col,4,GL_FLOAT,GL_FALSE,stride,(const void*)offsetof(TVert,r));
        glEnableVertexAttribArray((GLuint)a_t0);
        glVertexAttribPointer((GLuint)a_t0,4,GL_FLOAT,GL_FALSE,stride,(const void*)offsetof(TVert,t));
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D,0);
        glUniform1i(u_tex,0);
        glUniform1i(u_hastex,0);
        glUniform1i(u_tp,0);
        glUniform1i(u_atest,0);
        glUniform1f(u_aref,0.f);
        glUniform1i(u_vflip,1);
        glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE);
        glDisable(GL_BLEND); glDisable(GL_CULL_FACE); glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        e = glGetError();
        printf("[repro] rt%d setup err=0x%x\n", i, (unsigned)e);
        glDrawArrays(GL_TRIANGLES,0,3);
        e = glGetError();
        printf("[repro] rt%d draw err=0x%x\n", i, (unsigned)e);
        stats("afterdraw",W,H);
        glDisableVertexAttribArray((GLuint)a_pos);
        glDisableVertexAttribArray((GLuint)a_col);
        glDisableVertexAttribArray((GLuint)a_t0);
    }
    return 0;
}
