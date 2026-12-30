// Botoes em qualquer aparelho. O jogo usa a numeracao do R36S (B0 A1 X2 Y3 L1 4 R1 5 L2 6 R2 7 cima8 baixo9 esq10 dir11
// SELECT12 START13 L3 14 R3 15 Fn16; eixos 0/1 e 2/3). Outros sistemas numeram de outro jeito: o mapa do SDL (gamecontrollerdb, ou o
// que o PortMaster passa em SDL_GAMECONTROLLERCONFIG) diz qual e qual, e aqui os eventos e as leituras sao traduzidos.
// Se o mapa ja da a numeracao do R36S, ou se nao ha mapa, nada muda. Sem Fn no aparelho, L3 + R3 juntos fazem o papel dele.
#pragma once
namespace pad {
enum { NB = 17, FN = 16, L3 = 14, R3 = 15 };
struct Bind { char t = 0; int i = 0, m = 0; };   // 'b' botao, 'a' eixo (gatilho), 'h' hat + mascara
struct Map { SDL_JoystickID id = -1; bool on = false; Bind b[NB]; int ax[4] = {0, 1, 2, 3}; bool st[NB] = {}; };
static std::vector<Map> maps;
static Map* of(SDL_JoystickID id) { for (Map& m : maps) if (m.id == id) return m.on ? &m : nullptr; return nullptr; }
static Bind conv(const SDL_GameControllerButtonBind& q) { Bind b;
    if (q.bindType == SDL_CONTROLLER_BINDTYPE_BUTTON) { b.t = 'b'; b.i = q.value.button; }
    else if (q.bindType == SDL_CONTROLLER_BINDTYPE_AXIS) { b.t = 'a'; b.i = q.value.axis; }
    else if (q.bindType == SDL_CONTROLLER_BINDTYPE_HAT) { b.t = 'h'; b.i = q.value.hat.hat; b.m = q.value.hat.hat_mask; }
    return b; }
static void add(int dev) {
    SDL_Joystick* j = SDL_JoystickOpen(dev); if (!j) return;
    Map m; m.id = SDL_JoystickInstanceID(j); for (Map& o : maps) if (o.id == m.id) { SDL_JoystickClose(j); return; }
    fprintf(stderr, "joystick %d: %s botoes=%d eixos=%d hats=%d", dev, SDL_JoystickName(j), SDL_JoystickNumButtons(j), SDL_JoystickNumAxes(j), SDL_JoystickNumHats(j));
    SDL_GameController* g = SDL_IsGameController(dev) ? SDL_GameControllerOpen(dev) : nullptr;
    if (!g) { fprintf(stderr, " | sem mapa: numeracao direta\n"); maps.push_back(m); return; }
    static const int btn[NB] = {SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, -1, -1,
        SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_START,
        SDL_CONTROLLER_BUTTON_LEFTSTICK, SDL_CONTROLLER_BUTTON_RIGHTSTICK, SDL_CONTROLLER_BUTTON_GUIDE};
    bool same = true;
    for (int i = 0; i < NB; i++) {
        m.b[i] = conv(btn[i] >= 0 ? SDL_GameControllerGetBindForButton(g, (SDL_GameControllerButton)btn[i]) : SDL_GameControllerGetBindForAxis(g, i == 6 ? SDL_CONTROLLER_AXIS_TRIGGERLEFT : SDL_CONTROLLER_AXIS_TRIGGERRIGHT));
        same = same && m.b[i].t == 'b' && m.b[i].i == i; }
    for (int i = 0; i < 4; i++) { const Bind b = conv(SDL_GameControllerGetBindForAxis(g, (SDL_GameControllerAxis)i)); m.ax[i] = b.t == 'a' ? b.i : -1; same = same && m.ax[i] == i; }
    m.on = !same; fprintf(stderr, " | %s", same ? "numeracao do R36S\n" : "traduzido:");
    if (!same) { for (int i = 0; i < NB; i++) if (m.b[i].t) fprintf(stderr, " %d=%c%d", i, m.b[i].t, m.b[i].i); else fprintf(stderr, " %d=-", i); fprintf(stderr, " | eixos %d %d %d %d\n", m.ax[0], m.ax[1], m.ax[2], m.ax[3]); }
    maps.push_back(m); }
static int poll(SDL_Event* e) {
    while (SDL_PollEvent(e)) {
        if (e->type == SDL_JOYDEVICEADDED) { add(e->jdevice.which); return 1; }
        const bool bt = e->type == SDL_JOYBUTTONDOWN || e->type == SDL_JOYBUTTONUP;
        Map* m = bt ? of(e->jbutton.which) : e->type == SDL_JOYAXISMOTION ? of(e->jaxis.which) : nullptr;
        if (!m) return 1;
        const int raw = bt ? e->jbutton.button : e->jaxis.axis; int c = -1; bool dn = bt ? e->type == SDL_JOYBUTTONDOWN : e->jaxis.value > 16000;
        for (int i = 0; i < NB; i++) if (m->b[i].t == (bt ? 'b' : 'a') && m->b[i].i == raw) { c = i; break; }
        if (!bt) {
            int k = -1; for (int i = 0; i < 4; i++) if (m->ax[i] == raw) k = i;
            if (k >= 0) { e->jaxis.axis = (Uint8)k; return 1; }
            if (c < 0 || m->st[c] == dn) continue;   // gatilho: so interessa quando aperta ou solta
            const SDL_JoystickID id = e->jaxis.which; const Uint32 ts = e->jaxis.timestamp; SDL_zerop(e); e->type = dn ? SDL_JOYBUTTONDOWN : SDL_JOYBUTTONUP; e->jbutton.timestamp = ts; e->jbutton.which = id; e->jbutton.state = dn ? SDL_PRESSED : SDL_RELEASED; }
        if (c < 0) c = 20 + raw % 40;   // botao fora do mapa: continua podendo ser escolhido em Configurar botoes
        else { m->st[c] = dn; if (dn && !m->b[FN].t && ((c == L3 && m->st[R3]) || (c == R3 && m->st[L3]))) c = FN; }
        e->jbutton.button = (Uint8)c; return 1; }
    return 0; }
static int numButtons(SDL_Joystick* j) { return of(SDL_JoystickInstanceID(j)) ? 60 : SDL_JoystickNumButtons(j); }
static Uint8 button(SDL_Joystick* j, int b) {
    Map* m = of(SDL_JoystickInstanceID(j)); if (!m) return SDL_JoystickGetButton(j, b);
    if (b >= 20) return b - 20 < SDL_JoystickNumButtons(j) ? SDL_JoystickGetButton(j, b - 20) : 0;
    if (b < 0 || b >= NB) return 0;
    if (b == FN && !m->b[FN].t) return button(j, L3) && button(j, R3);
    const Bind& q = m->b[b]; return q.t == 'b' ? SDL_JoystickGetButton(j, q.i) : q.t == 'a' ? SDL_JoystickGetAxis(j, q.i) > 16000 : q.t == 'h' ? (SDL_JoystickGetHat(j, q.i) & q.m) != 0 : 0; }
static int numAxes(SDL_Joystick* j) { Map* m = of(SDL_JoystickInstanceID(j)); return !m ? SDL_JoystickNumAxes(j) : m->ax[2] >= 0 && m->ax[3] >= 0 ? 4 : m->ax[0] >= 0 ? 2 : 0; }
static Sint16 axis(SDL_Joystick* j, int a) { Map* m = of(SDL_JoystickInstanceID(j)); return !m ? SDL_JoystickGetAxis(j, a) : a >= 0 && a < 4 && m->ax[a] >= 0 ? SDL_JoystickGetAxis(j, m->ax[a]) : (Sint16)0; }
}
#define SDL_PollEvent pad::poll
#define SDL_JoystickNumButtons pad::numButtons
#define SDL_JoystickGetButton pad::button
#define SDL_JoystickNumAxes pad::numAxes
#define SDL_JoystickGetAxis pad::axis
