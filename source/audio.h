// Moteur audio portable (audio.c) ; la sortie 3DS est dans main.c
#pragma once
#include "vm.h"
#define SND_RATE 22050
#define SND_BLK 64
extern int snd_enabled;
int  snd_new(const u8 *d, u32 n, int kind);   // kind : 0 detection, 1 sequence de tonalites ; 0 si format inconnu
int  snd_play(int id, int loops);             // loops < 0 : sans fin ; 0 si l'identifiant n'existe plus
void snd_stop(int id); int snd_playing(int id); // -1 : n'existe plus
void snd_free(int id); void snd_vol(int id, int v); int snd_ms(int id, int dur); void snd_seek(int id, int ms);
void snd_tone(int key, int ms, int vol); void snd_reset(void);
void snd_mix(s16 *out, int n);                // n multiple de SND_BLK
