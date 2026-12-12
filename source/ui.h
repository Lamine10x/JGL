// Launcher et clavier tactile : logique et dessin portables dans des surfaces ARGB
#pragma once
#include "vm.h"
#define JGL_VERSION "v1.0.0"
enum { MODE_SMOOTH, MODE_SHARP, MODE_STRETCH, MODE_ROTATE, MODE_TURN, NMODE };
#define SHOT_W 117
#define SHOT_H 156
typedef struct { char file[256], name[96], vendor[64], version[24], icon[128]; u32 *ipx; s16 iw, ih; s16 w, h; u32 size, secs; s64 last; u8 loaded, mode, fav, stars, speed, det, net, keyed, diag; s16 key[6]; } Game; // key : boutons A B X Y L R
extern Game *games; extern int ngames; extern char uiMsg[200], uiSearch[40], uiClock[8]; extern int uiBatt, uiSound, uiNoDsp;
#define NSPEED 6
extern const s16 uiSpeed[NSPEED];
// touches et resultats du launcher
enum { K_UP, K_DOWN, K_LEFT, K_RIGHT, K_A, K_B, K_X, K_Y, K_L, K_START };
enum { UI_NONE, UI_REDRAW, UI_PLAY, UI_SEARCH, UI_RESCAN, UI_HOME, UI_QUIT };
void  ui_scan(const char *root);               // root = sdmc:/jgl ; lit aussi la langue choisie
Game *ui_game(void);                           // jeu selectionne ou NULL
int   ui_key(int k); int ui_touch(int x, int y);
#define ACT_TOUCH 2000 // bouton qui touche le milieu de l'ecran
void  keys_default(Game *g);                  // touches conseillees si le joueur n'a rien choisi
int   ui_tick(s64 now);                        // animations : 1 = redessiner le haut, 2 = le bas
extern int uiMusic; extern float uiEye; // oeil dessine : 0 sans relief, + gauche, - droite
int   ui_mood(void);                           // 1 : theme sombre (musique en mineur)
void  ui_home_lut(u16 *lut);                   // couleurs de l'accueil selon le theme
int   ui_theme(void);
extern int uiCovers, uiBips, uiAnim;          // reglages : jaquettes, sons du menu, animations
enum { BIP_MOVE, BIP_OK, BIP_BACK, BIP_PLAY }; void plat_bip(int k); // son du menu (main.c)
void  ui_refresh(void);                        // apres une recherche ou une partie
void  ui_save(const char *root, Game *g);
void  ui_save_dir(const char *root, Game *g, char *out, int n);
void  ui_save_shot(const char *root, Game *g, const u32 *px, int w, int h);
void  ui_err_begin(void); void ui_err_log(const char *line); // erreurs de la partie en cours
void  ui_err_end(int code, int quit, int secs);              // ouvre l'ecran d'erreur s'il le faut
void  ui_draw_top(Surf *s); void ui_draw_bottom(Surf *s); void ui_draw_loading(Surf *s); void ui_draw_home(Surf *s);
enum { PAD_MODE = 1000, PAD_STYLUS, PAD_QUIT, PAD_KEYS };
#define BAR_W 64  // barre de commandes du mode stylet : colonne a droite (jeu droit)
#define BAR_H 48  // ou bande en bas (jeu couche)
void  bar_draw(Surf *s, int col, int pressed, int askQuit);
int   bar_hit(int col, int x, int y);
void  pad_draw(Surf *s, int pressed, int askQuit);
int   pad_hit(int x, int y);                   // code de touche MIDP ou PAD_*, 0 si rien
