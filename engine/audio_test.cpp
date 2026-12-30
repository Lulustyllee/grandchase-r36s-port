#include "audio.h"
int main(){ if(!audioInit())return 1; printf("%d\n",audioLoad("converted/sound")); playBgm("title"); playSfx("ui_ok"); SDL_Delay(200); audioShutdown(); return 0; }
