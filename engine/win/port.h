// Camada do Windows (GrandChase.exe): janela redimensionavel, controle USB no layout do R36S, F5 recarrega.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <direct.h>
#undef near
#undef far
#undef DrawText
#undef min
#undef max
static void gcReload();   // gcgame.cpp: salva e reabre no mesmo ponto
static int setenv(const char* k, const char* v, int) { return _putenv_s(k, v); }
#undef glShaderSource
#define glShaderSource gcShaderSource
static void gcShaderSource(GLuint sh, GLsizei n, const char* const* src, const GLint*) { std::string t = "#version 100\n"; for (int i = 0; i < n; i++) t += src[i]; const char* c = t.c_str(); p_glShaderSource(sh, 1, &c, nullptr); }
namespace winport {
static SDL_Window* win = nullptr; static int VW = 640, VH = 480; static bool btn[17]; static float ax[4]; static std::string exe;
static SDL_GameController* pad = nullptr;
// indices crus do R36S: B0 A1 X2 Y3 L1 4 R1 5 L2 6 R2 7 dpad 8-11 SELECT12 START13 L3 14 R3 15 FN16 (pelo rotulo do botao)
static int mapBtn(int b) { switch (b) { case SDL_CONTROLLER_BUTTON_A: return 1; case SDL_CONTROLLER_BUTTON_B: return 0; case SDL_CONTROLLER_BUTTON_X: return 2; case SDL_CONTROLLER_BUTTON_Y: return 3;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return 4; case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return 5; case SDL_CONTROLLER_BUTTON_DPAD_UP: return 8; case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return 9; case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return 10; case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return 11;
    case SDL_CONTROLLER_BUTTON_BACK: return 12; case SDL_CONTROLLER_BUTTON_START: return 13; case SDL_CONTROLLER_BUTTON_LEFTSTICK: return 14; case SDL_CONTROLLER_BUTTON_RIGHTSTICK: return 15; case SDL_CONTROLLER_BUTTON_GUIDE: return 16; } return -1; }
static void openPads() { if (pad && SDL_GameControllerGetAttached(pad)) return; if (pad) { SDL_GameControllerClose(pad); pad = nullptr; memset(btn, 0, sizeof btn); memset(ax, 0, sizeof ax); }
    for (int i = 0; i < SDL_NumJoysticks() && !pad; i++) if (SDL_IsGameController(i)) { pad = SDL_GameControllerOpen(i); if (pad) fprintf(stderr, "controle USB: %s\n", SDL_GameControllerName(pad)); } }
static void rect(int& x, int& y, int& w, int& h) { int ww = 640, wh = 480; if (win) SDL_GetWindowSize(win, &ww, &wh); w = ww; h = ww * VH / VW; if (h > wh) { h = wh; w = wh * VW / VH; } x = (ww - w) / 2; y = (wh - h) / 2; }
static void mouse(int& x, int& y) { int rx, ry, rw, rh; rect(rx, ry, rw, rh); if (rw < 1) rw = 1; if (rh < 1) rh = 1; x = (x - rx) * VW / rw; y = (y - ry) * VH / rh; }
static int press(SDL_Event* e, int b, bool down) { btn[b] = down; SDL_Event n; memset(&n, 0, sizeof n); n.type = down ? SDL_JOYBUTTONDOWN : SDL_JOYBUTTONUP; n.jbutton.button = (Uint8)b; n.jbutton.state = down; *e = n; return 1; }
static int poll(SDL_Event* e) {
    if (const char* f = getenv("GCTEST_F5")) if (atof(f) > 0 && SDL_GetTicks() > atof(f) * 1000) { setenv("GCTEST_F5", "0", 1); fprintf(stderr, "teste F5\n"); gcReload(); }
    while (SDL_PollEvent(e)) switch (e->type) {
        case SDL_JOYBUTTONDOWN: case SDL_JOYBUTTONUP: case SDL_JOYAXISMOTION: case SDL_JOYHATMOTION: continue;   // so a versao traduzida
        case SDL_CONTROLLERDEVICEADDED: case SDL_CONTROLLERDEVICEREMOVED: openPads(); continue;
        case SDL_CONTROLLERBUTTONDOWN: case SDL_CONTROLLERBUTTONUP: { int b = mapBtn(e->cbutton.button); if (b < 0) continue; return press(e, b, e->type == SDL_CONTROLLERBUTTONDOWN); }
        case SDL_CONTROLLERAXISMOTION: { int a = e->caxis.axis; float v = e->caxis.value / 32767.f; if (a >= SDL_CONTROLLER_AXIS_TRIGGERLEFT) { int b = a == SDL_CONTROLLER_AXIS_TRIGGERLEFT ? 6 : 7; bool d = v > (btn[b] ? 0.25f : 0.45f); if (d == btn[b]) continue; return press(e, b, d); }
            if (a > 3) continue; ax[a] = v; SDL_Event n; memset(&n, 0, sizeof n); n.type = SDL_JOYAXISMOTION; n.jaxis.axis = (Uint8)a; n.jaxis.value = (Sint16)(v * 32767); *e = n; return 1; }
        case SDL_MOUSEMOTION: mouse(e->motion.x, e->motion.y); return 1;
        case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP: mouse(e->button.x, e->button.y); return 1;
        case SDL_KEYDOWN: if (!e->key.repeat && e->key.keysym.sym == SDLK_F5) { gcReload(); continue; }
            if (!e->key.repeat && e->key.keysym.sym == SDLK_F11 && win) { bool f = SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN_DESKTOP; SDL_SetWindowFullscreen(win, f ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP); continue; } return 1;
        default: return 1; }
    return 0; }
static int numJoy() { return pad ? 1 : 0; }
static SDL_Joystick* fake(int) { return pad ? SDL_GameControllerGetJoystick(pad) : nullptr; }
static Uint8 getBtn(SDL_Joystick*, int b) { return b >= 0 && b < 17 && btn[b]; }
static Sint16 getAx(SDL_Joystick*, int a) { return a >= 0 && a < 4 ? (Sint16)(ax[a] * 32767) : 0; }
static SDL_Window* mkWindow(const char*, int x, int y, int w, int h, Uint32 fl) {
    if (getenv("GCTEST_WINDOW") && strcmp(getenv("GCTEST_WINDOW"), "show")) fl |= SDL_WINDOW_HIDDEN; int ww = w, wh = h; SDL_Rect r;
    if (SDL_GetDisplayUsableBounds(0, &r) == 0) { int k = std::min(r.w * 9 / 10 * 2 / w, r.h * 9 / 10 * 2 / h); if (k > 2) { ww = w * k / 2; wh = h * k / 2; } } fl &= ~SDL_WINDOW_FULLSCREEN_DESKTOP;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_COMPATIBILITY); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);   // 4.1 aceita shader ES (#version 100)
    win = SDL_CreateWindow("GrandChase (teste no PC)", x, y, ww, wh, fl | SDL_WINDOW_RESIZABLE); if (win) SDL_SetWindowMinimumSize(win, w, h); return win; }
static SDL_GLContext mkCtx(SDL_Window* w) { SDL_GLContext c = SDL_GL_CreateContext(w); if (c && !gcwinLoadGL()) { fprintf(stderr, "driver sem OpenGL ES 2\n"); SDL_GL_DeleteContext(c); return nullptr; } return c; }
// o jogo desenha 640x480 no canto da janela; aqui isso vira textura e cobre a janela toda, mantendo 4:3
static void swap(SDL_Window* w) {
    static GLuint tex = 0, pr = 0; int dw, dh, x, y, rw, rh; SDL_GL_GetDrawableSize(w, &dw, &dh); if (dw == VW && dh == VH) { SDL_GL_SwapWindow(w); return; } rect(x, y, rw, rh);
    if (!pr) { const char* v = "attribute vec2 p; varying vec2 t; void main(){ t=p; gl_Position=vec4(p*2.0-1.0,0.0,1.0); }"; const char* f = "precision mediump float; uniform sampler2D s; varying vec2 t; void main(){ gl_FragColor=vec4(texture2D(s,t).rgb,1.0); }";
        pr = glCreateProgram(); GLuint a = glCreateShader(GL_VERTEX_SHADER), b = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(a, 1, &v, nullptr); glCompileShader(a); glShaderSource(b, 1, &f, nullptr); glCompileShader(b); glAttachShader(pr, a); glAttachShader(pr, b); glBindAttribLocation(pr, 7, "p"); glLinkProgram(pr); }
    GLint op, ot, ob, oa, vp[4]; glGetIntegerv(GL_ACTIVE_TEXTURE, &oa); glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_CURRENT_PROGRAM, &op); glGetIntegerv(GL_TEXTURE_BINDING_2D, &ot); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &ob); glGetIntegerv(GL_VIEWPORT, vp);
    const GLenum caps[4] = {GL_BLEND, GL_DEPTH_TEST, GL_SCISSOR_TEST, GL_CULL_FACE}; bool on[4]; for (int i = 0; i < 4; i++) { on[i] = glIsEnabled(caps[i]); glDisable(caps[i]); }
    if (!tex) glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex); glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 0, 0, VW, VH, 0); for (GLenum q : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, q, GL_LINEAR); for (GLenum q : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, q, GL_CLAMP_TO_EDGE);
    GLfloat cc[4]; (void)cc; glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); glViewport(x, dh - y - rh, rw, rh); static const float q[] = {0, 0, 1, 0, 0, 1, 1, 1}; static GLuint vb = 0; if (!vb) { glGenBuffers(1, &vb); glBindBuffer(GL_ARRAY_BUFFER, vb); glBufferData(GL_ARRAY_BUFFER, sizeof q, q, GL_STATIC_DRAW); }
    glUseProgram(pr); glBindBuffer(GL_ARRAY_BUFFER, vb); glEnableVertexAttribArray(7); glVertexAttribPointer(7, 2, GL_FLOAT, GL_FALSE, 0, nullptr); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); glDisableVertexAttribArray(7);
    if (const char* fs = getenv("GCTEST_FULLSHOT")) { static int nf = 0; if (++nf % 200 == 0) { std::vector<unsigned char> px(dw * dh * 4); glReadPixels(0, 0, dw, dh, GL_RGBA, GL_UNSIGNED_BYTE, px.data()); if (FILE* o = fopen(fs, "wb")) { fprintf(o, "P6 %d %d 255\n", dw, dh); for (int j = dh - 1; j >= 0; j--) for (int i = 0; i < dw; i++) fwrite(&px[(j * dw + i) * 4], 1, 3, o); fclose(o); } } }
    SDL_GL_SwapWindow(w); for (int i = 0; i < 4; i++) if (on[i]) glEnable(caps[i]); glViewport(vp[0], vp[1], vp[2], vp[3]); glUseProgram(op); glBindTexture(GL_TEXTURE_2D, ot); glBindBuffer(GL_ARRAY_BUFFER, ob); glActiveTexture(oa); }
static void init(int& argc, char**& argv) {   // dois cliques: acha build/game ao lado do exe e guarda o save em save_pc
    char b[MAX_PATH]; GetModuleFileNameA(nullptr, b, MAX_PATH); exe = b; std::string dir = exe.substr(0, exe.find_last_of("\\/")); for (char& c : dir) if (c == '\\') c = '/';
    if (!getenv("GC_SAVEDIR")) setenv("GC_SAVEDIR", (dir + "/save_pc").c_str(), 1); _mkdir(getenv("GC_SAVEDIR")); if (!getenv("GC_FPS")) setenv("GC_FPS", "60", 1); if (!getenv("GCTEST_WINDOW")) setenv("GCTEST_WINDOW", "show", 1);
    if (argc < 2) { static std::string root = dir + "/build/game"; static char* av[3]; av[0] = argv[0]; av[1] = &root[0]; av[2] = nullptr; argv = av; argc = 2; freopen((std::string(getenv("GC_SAVEDIR")) + "/log.txt").c_str(), "w", stderr); setvbuf(stderr, nullptr, _IONBF, 0); } }
static void respawn(const std::string& at) { setenv("GC_RESUME", at.c_str(), 1); std::string cmd = GetCommandLineA(); STARTUPINFOA si; memset(&si, 0, sizeof si); si.cb = sizeof si; PROCESS_INFORMATION pi;
    if (CreateProcessA(exe.c_str(), &cmd[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) { SDL_Quit(); ExitProcess(0); } }
}
#define SDL_PollEvent winport::poll
#define SDL_NumJoysticks winport::numJoy
#define SDL_JoystickOpen winport::fake
#define SDL_JoystickFromInstanceID winport::fake
#define SDL_JoystickGetButton winport::getBtn
#define SDL_JoystickNumButtons(j) 17
#define SDL_JoystickGetAxis winport::getAx
#define SDL_JoystickNumAxes(j) 4
#define SDL_JoystickNumHats(j) 0
#define SDL_CreateWindow winport::mkWindow
#define SDL_GL_CreateContext winport::mkCtx
#define SDL_GL_SwapWindow winport::swap
#define SDL_GL_GetDrawableSize(w, a, b) (*(a) = 640, *(b) = 480)
