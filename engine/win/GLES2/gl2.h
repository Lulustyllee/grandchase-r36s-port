// Windows: carrega as funcoes do OpenGL ES 2 em tempo de execucao (driver da placa). Gerado por mim, sem ANGLE.
#pragma once
#define SDL_USE_BUILTIN_OPENGL_DEFINITIONS
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengles2.h>
#define GCWIN_GL(X) X(glActiveTexture) X(glAttachShader) X(glBindAttribLocation) X(glBindBuffer) X(glBindTexture) X(glBlendFunc) X(glBufferData) X(glBufferSubData) X(glClear) X(glClearColor) X(glCompileShader) X(glCopyTexImage2D) X(glCreateProgram) X(glCreateShader) X(glDeleteTextures) X(glDepthMask) X(glDisable) X(glDisableVertexAttribArray) X(glDrawArrays) X(glDrawElements) X(glEnable) X(glEnableVertexAttribArray) X(glFlush) X(glGenBuffers) X(glGenTextures) X(glGetAttribLocation) X(glGetError) X(glGetIntegerv) X(glGetProgramiv) X(glGetShaderInfoLog) X(glGetShaderiv) X(glGetString) X(glGetUniformLocation) X(glGetVertexAttribiv) X(glIsEnabled) X(glLinkProgram) X(glPixelStorei) X(glReadPixels) X(glScissor) X(glShaderSource) X(glTexImage2D) X(glTexParameteri) X(glTexSubImage2D) X(glUniform1i) X(glUniform3f) X(glUniform4f) X(glUniform4fv) X(glUniformMatrix4fv) X(glUseProgram) X(glVertexAttribPointer) X(glViewport) X(glBindFramebuffer) X(glBindRenderbuffer) X(glBlendColor) X(glCheckFramebufferStatus) X(glDeleteFramebuffers) X(glDeleteRenderbuffers) X(glDeleteShader) X(glFramebufferRenderbuffer) X(glFramebufferTexture2D) X(glGenFramebuffers) X(glGenRenderbuffers) X(glRenderbufferStorage)
#define X(f) static decltype(&f) p_##f = nullptr;
GCWIN_GL(X)
#undef X
static bool gcwinLoadGL() { bool ok = true;
    p_glBindFramebuffer = (decltype(p_glBindFramebuffer))SDL_GL_GetProcAddress("glBindFramebuffer"); ok = ok && p_glBindFramebuffer;
    p_glBindRenderbuffer = (decltype(p_glBindRenderbuffer))SDL_GL_GetProcAddress("glBindRenderbuffer"); ok = ok && p_glBindRenderbuffer;
    p_glBlendColor = (decltype(p_glBlendColor))SDL_GL_GetProcAddress("glBlendColor"); ok = ok && p_glBlendColor;
    p_glCheckFramebufferStatus = (decltype(p_glCheckFramebufferStatus))SDL_GL_GetProcAddress("glCheckFramebufferStatus"); ok = ok && p_glCheckFramebufferStatus;
    p_glDeleteFramebuffers = (decltype(p_glDeleteFramebuffers))SDL_GL_GetProcAddress("glDeleteFramebuffers"); ok = ok && p_glDeleteFramebuffers;
    p_glDeleteRenderbuffers = (decltype(p_glDeleteRenderbuffers))SDL_GL_GetProcAddress("glDeleteRenderbuffers"); ok = ok && p_glDeleteRenderbuffers;
    p_glDeleteShader = (decltype(p_glDeleteShader))SDL_GL_GetProcAddress("glDeleteShader"); ok = ok && p_glDeleteShader;
    p_glFramebufferRenderbuffer = (decltype(p_glFramebufferRenderbuffer))SDL_GL_GetProcAddress("glFramebufferRenderbuffer"); ok = ok && p_glFramebufferRenderbuffer;
    p_glFramebufferTexture2D = (decltype(p_glFramebufferTexture2D))SDL_GL_GetProcAddress("glFramebufferTexture2D"); ok = ok && p_glFramebufferTexture2D;
    p_glGenFramebuffers = (decltype(p_glGenFramebuffers))SDL_GL_GetProcAddress("glGenFramebuffers"); ok = ok && p_glGenFramebuffers;
    p_glGenRenderbuffers = (decltype(p_glGenRenderbuffers))SDL_GL_GetProcAddress("glGenRenderbuffers"); ok = ok && p_glGenRenderbuffers;
    p_glRenderbufferStorage = (decltype(p_glRenderbufferStorage))SDL_GL_GetProcAddress("glRenderbufferStorage"); ok = ok && p_glRenderbufferStorage;
    p_glActiveTexture = (decltype(p_glActiveTexture))SDL_GL_GetProcAddress("glActiveTexture"); ok = ok && p_glActiveTexture;
    p_glAttachShader = (decltype(p_glAttachShader))SDL_GL_GetProcAddress("glAttachShader"); ok = ok && p_glAttachShader;
    p_glBindAttribLocation = (decltype(p_glBindAttribLocation))SDL_GL_GetProcAddress("glBindAttribLocation"); ok = ok && p_glBindAttribLocation;
    p_glBindBuffer = (decltype(p_glBindBuffer))SDL_GL_GetProcAddress("glBindBuffer"); ok = ok && p_glBindBuffer;
    p_glBindTexture = (decltype(p_glBindTexture))SDL_GL_GetProcAddress("glBindTexture"); ok = ok && p_glBindTexture;
    p_glBlendFunc = (decltype(p_glBlendFunc))SDL_GL_GetProcAddress("glBlendFunc"); ok = ok && p_glBlendFunc;
    p_glBufferData = (decltype(p_glBufferData))SDL_GL_GetProcAddress("glBufferData"); ok = ok && p_glBufferData;
    p_glBufferSubData = (decltype(p_glBufferSubData))SDL_GL_GetProcAddress("glBufferSubData"); ok = ok && p_glBufferSubData;
    p_glClear = (decltype(p_glClear))SDL_GL_GetProcAddress("glClear"); ok = ok && p_glClear;
    p_glClearColor = (decltype(p_glClearColor))SDL_GL_GetProcAddress("glClearColor"); ok = ok && p_glClearColor;
    p_glCompileShader = (decltype(p_glCompileShader))SDL_GL_GetProcAddress("glCompileShader"); ok = ok && p_glCompileShader;
    p_glCopyTexImage2D = (decltype(p_glCopyTexImage2D))SDL_GL_GetProcAddress("glCopyTexImage2D"); ok = ok && p_glCopyTexImage2D;
    p_glCreateProgram = (decltype(p_glCreateProgram))SDL_GL_GetProcAddress("glCreateProgram"); ok = ok && p_glCreateProgram;
    p_glCreateShader = (decltype(p_glCreateShader))SDL_GL_GetProcAddress("glCreateShader"); ok = ok && p_glCreateShader;
    p_glDeleteTextures = (decltype(p_glDeleteTextures))SDL_GL_GetProcAddress("glDeleteTextures"); ok = ok && p_glDeleteTextures;
    p_glDepthMask = (decltype(p_glDepthMask))SDL_GL_GetProcAddress("glDepthMask"); ok = ok && p_glDepthMask;
    p_glDisable = (decltype(p_glDisable))SDL_GL_GetProcAddress("glDisable"); ok = ok && p_glDisable;
    p_glDisableVertexAttribArray = (decltype(p_glDisableVertexAttribArray))SDL_GL_GetProcAddress("glDisableVertexAttribArray"); ok = ok && p_glDisableVertexAttribArray;
    p_glDrawArrays = (decltype(p_glDrawArrays))SDL_GL_GetProcAddress("glDrawArrays"); ok = ok && p_glDrawArrays;
    p_glDrawElements = (decltype(p_glDrawElements))SDL_GL_GetProcAddress("glDrawElements"); ok = ok && p_glDrawElements;
    p_glEnable = (decltype(p_glEnable))SDL_GL_GetProcAddress("glEnable"); ok = ok && p_glEnable;
    p_glEnableVertexAttribArray = (decltype(p_glEnableVertexAttribArray))SDL_GL_GetProcAddress("glEnableVertexAttribArray"); ok = ok && p_glEnableVertexAttribArray;
    p_glFlush = (decltype(p_glFlush))SDL_GL_GetProcAddress("glFlush"); ok = ok && p_glFlush;
    p_glGenBuffers = (decltype(p_glGenBuffers))SDL_GL_GetProcAddress("glGenBuffers"); ok = ok && p_glGenBuffers;
    p_glGenTextures = (decltype(p_glGenTextures))SDL_GL_GetProcAddress("glGenTextures"); ok = ok && p_glGenTextures;
    p_glGetAttribLocation = (decltype(p_glGetAttribLocation))SDL_GL_GetProcAddress("glGetAttribLocation"); ok = ok && p_glGetAttribLocation;
    p_glGetError = (decltype(p_glGetError))SDL_GL_GetProcAddress("glGetError"); ok = ok && p_glGetError;
    p_glGetIntegerv = (decltype(p_glGetIntegerv))SDL_GL_GetProcAddress("glGetIntegerv"); ok = ok && p_glGetIntegerv;
    p_glGetProgramiv = (decltype(p_glGetProgramiv))SDL_GL_GetProcAddress("glGetProgramiv"); ok = ok && p_glGetProgramiv;
    p_glGetShaderInfoLog = (decltype(p_glGetShaderInfoLog))SDL_GL_GetProcAddress("glGetShaderInfoLog"); ok = ok && p_glGetShaderInfoLog;
    p_glGetShaderiv = (decltype(p_glGetShaderiv))SDL_GL_GetProcAddress("glGetShaderiv"); ok = ok && p_glGetShaderiv;
    p_glGetString = (decltype(p_glGetString))SDL_GL_GetProcAddress("glGetString"); ok = ok && p_glGetString;
    p_glGetUniformLocation = (decltype(p_glGetUniformLocation))SDL_GL_GetProcAddress("glGetUniformLocation"); ok = ok && p_glGetUniformLocation;
    p_glGetVertexAttribiv = (decltype(p_glGetVertexAttribiv))SDL_GL_GetProcAddress("glGetVertexAttribiv"); ok = ok && p_glGetVertexAttribiv;
    p_glIsEnabled = (decltype(p_glIsEnabled))SDL_GL_GetProcAddress("glIsEnabled"); ok = ok && p_glIsEnabled;
    p_glLinkProgram = (decltype(p_glLinkProgram))SDL_GL_GetProcAddress("glLinkProgram"); ok = ok && p_glLinkProgram;
    p_glPixelStorei = (decltype(p_glPixelStorei))SDL_GL_GetProcAddress("glPixelStorei"); ok = ok && p_glPixelStorei;
    p_glReadPixels = (decltype(p_glReadPixels))SDL_GL_GetProcAddress("glReadPixels"); ok = ok && p_glReadPixels;
    p_glScissor = (decltype(p_glScissor))SDL_GL_GetProcAddress("glScissor"); ok = ok && p_glScissor;
    p_glShaderSource = (decltype(p_glShaderSource))SDL_GL_GetProcAddress("glShaderSource"); ok = ok && p_glShaderSource;
    p_glTexImage2D = (decltype(p_glTexImage2D))SDL_GL_GetProcAddress("glTexImage2D"); ok = ok && p_glTexImage2D;
    p_glTexParameteri = (decltype(p_glTexParameteri))SDL_GL_GetProcAddress("glTexParameteri"); ok = ok && p_glTexParameteri;
    p_glTexSubImage2D = (decltype(p_glTexSubImage2D))SDL_GL_GetProcAddress("glTexSubImage2D"); ok = ok && p_glTexSubImage2D;
    p_glUniform1i = (decltype(p_glUniform1i))SDL_GL_GetProcAddress("glUniform1i"); ok = ok && p_glUniform1i;
    p_glUniform3f = (decltype(p_glUniform3f))SDL_GL_GetProcAddress("glUniform3f"); ok = ok && p_glUniform3f;
    p_glUniform4f = (decltype(p_glUniform4f))SDL_GL_GetProcAddress("glUniform4f"); ok = ok && p_glUniform4f;
    p_glUniform4fv = (decltype(p_glUniform4fv))SDL_GL_GetProcAddress("glUniform4fv"); ok = ok && p_glUniform4fv;
    p_glUniformMatrix4fv = (decltype(p_glUniformMatrix4fv))SDL_GL_GetProcAddress("glUniformMatrix4fv"); ok = ok && p_glUniformMatrix4fv;
    p_glUseProgram = (decltype(p_glUseProgram))SDL_GL_GetProcAddress("glUseProgram"); ok = ok && p_glUseProgram;
    p_glVertexAttribPointer = (decltype(p_glVertexAttribPointer))SDL_GL_GetProcAddress("glVertexAttribPointer"); ok = ok && p_glVertexAttribPointer;
    p_glViewport = (decltype(p_glViewport))SDL_GL_GetProcAddress("glViewport"); ok = ok && p_glViewport;
    return ok; }
#define glActiveTexture p_glActiveTexture
#define glAttachShader p_glAttachShader
#define glBindAttribLocation p_glBindAttribLocation
#define glBindBuffer p_glBindBuffer
#define glBindTexture p_glBindTexture
#define glBlendFunc p_glBlendFunc
#define glBufferData p_glBufferData
#define glBufferSubData p_glBufferSubData
#define glClear p_glClear
#define glClearColor p_glClearColor
#define glCompileShader p_glCompileShader
#define glCopyTexImage2D p_glCopyTexImage2D
#define glCreateProgram p_glCreateProgram
#define glBindFramebuffer p_glBindFramebuffer
#define glBindRenderbuffer p_glBindRenderbuffer
#define glBlendColor p_glBlendColor
#define glCheckFramebufferStatus p_glCheckFramebufferStatus
#define glDeleteFramebuffers p_glDeleteFramebuffers
#define glDeleteRenderbuffers p_glDeleteRenderbuffers
#define glDeleteShader p_glDeleteShader
#define glFramebufferRenderbuffer p_glFramebufferRenderbuffer
#define glFramebufferTexture2D p_glFramebufferTexture2D
#define glGenFramebuffers p_glGenFramebuffers
#define glGenRenderbuffers p_glGenRenderbuffers
#define glRenderbufferStorage p_glRenderbufferStorage
#define glCreateShader p_glCreateShader
#define glDeleteTextures p_glDeleteTextures
#define glDepthMask p_glDepthMask
#define glDisable p_glDisable
#define glDisableVertexAttribArray p_glDisableVertexAttribArray
#define glDrawArrays p_glDrawArrays
#define glDrawElements p_glDrawElements
#define glEnable p_glEnable
#define glEnableVertexAttribArray p_glEnableVertexAttribArray
#define glFlush p_glFlush
#define glGenBuffers p_glGenBuffers
#define glGenTextures p_glGenTextures
#define glGetAttribLocation p_glGetAttribLocation
#define glGetError p_glGetError
#define glGetIntegerv p_glGetIntegerv
#define glGetProgramiv p_glGetProgramiv
#define glGetShaderInfoLog p_glGetShaderInfoLog
#define glGetShaderiv p_glGetShaderiv
#define glGetString p_glGetString
#define glGetUniformLocation p_glGetUniformLocation
#define glGetVertexAttribiv p_glGetVertexAttribiv
#define glIsEnabled p_glIsEnabled
#define glLinkProgram p_glLinkProgram
#define glPixelStorei p_glPixelStorei
#define glReadPixels p_glReadPixels
#define glScissor p_glScissor
#define glShaderSource p_glShaderSource
#define glTexImage2D p_glTexImage2D
#define glTexParameteri p_glTexParameteri
#define glTexSubImage2D p_glTexSubImage2D
#define glUniform1i p_glUniform1i
#define glUniform3f p_glUniform3f
#define glUniform4f p_glUniform4f
#define glUniform4fv p_glUniform4fv
#define glUniformMatrix4fv p_glUniformMatrix4fv
#define glUseProgram p_glUseProgram
#define glVertexAttribPointer p_glVertexAttribPointer
#define glViewport p_glViewport
