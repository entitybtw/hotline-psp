// The button layouts the player can choose on the Controls page, and what each one calls its buttons. Everything that names a button asks here (prompt("...") in tools/project.py): the page, the tutorial, the hints during play
#include "engine.h"
#include "controls.h"
#include "layout.h"
#include "rt.h"
#include <map>
#include <string>
int padLayout = CLASSIC, padAssist = 0, padStick = 0;      // recordings and tests start like this; the PSP starts with MODERN and the assist (psp_main.cpp)
// the button pictures, characters of tools/psp_art.py
#define X_ "\1"
#define O_ "\2"
#define SQ_ "\3"
#define TRI_ "\4"
#define L_ "\5"
#define R_ "\6"
#define UP_ "\7"
#define DOWN_ "\x08"
#define LEFT_ "\x0e"
#define NUB_ "\x0f"
#define PAD_ "\x10"
#define NUP_ "\x11"
#define NDOWN_ "\x12"
#define NLEFT_ "\x13"
#define RIGHT_ "\x14"
static const char* const NAMES[LAYOUTS] = {"Classic", "Modern", "D-Pad"};
static const char* word(const char* en) { return en; }
static std::string button(unsigned mask) {
  static const struct { unsigned bit; const char* s; } B[] = {{P_TRIANGLE, TRI_}, {P_CIRCLE, O_}, {P_SQUARE, SQ_}, {P_CROSS, X_}, {P_L, L_}, {P_R, R_}, {P_UP, UP_}, {P_DOWN, DOWN_}, {P_LEFT, LEFT_}, {P_RIGHT, RIGHT_}, {P_START, "START"}, {P_SELECT, "SELECT"}};
  std::string o; for (auto& b : B) if (mask & b.bit) { if (!o.empty()) o += "+"; o += b.s; } return o.empty() ? std::string(word("NONE")) : o;
}
static std::string bindText(unsigned mask, int layout, unsigned plain, const char* dpadGlyph) {
  if (layout == DPAD && mask == plain) return scheme.stick ? button(plain == P_UP ? scheme.aimU : scheme.aimD) : dpadGlyph;
  return button(mask);
}
Str layoutButtonText(unsigned mask) { return Str::copy(button(mask).c_str()); }
Str prompt(const Str& k) {
  const char* s = k.c(); const int layout = layoutBase(padLayout); const bool padWalk = layout == DPAD;
  auto tap = [](const char* w, const std::string& b) { return std::string(w) + " " + b; };
  if (!strcmp(s, "assist")) return Str::copy(padAssist ? "On" : "Off");
  if (!strcmp(s, "assistlabel")) return Str::copy(word("AIM ASSIST"));
  if (!strcmp(s, "renameword")) return Str::copy(word("RENAME"));
  if (!strcmp(s, "newpreset")) return Str::copy(word("NEW PRESET"));
  if (!strcmp(s, "deleteword")) return Str::copy(word("DELETE PRESET"));
  if (!strcmp(s, "deleteconfirm")) return Str::copy(word("PRESS SELECT AGAIN"));
  if (!strcmp(s, "stick")) return Str::copy(word(scheme.stick ? "STICK" : "BUTTONS"));
  if (!strcmp(s, "sticklabel")) return Str::copy(word("AIM WITH"));
  const bool faceWalk = scheme.stick && !padWalk;
  if (!strcmp(s, "aim") || !strcmp(s, "aimword") || (faceWalk && (!strcmp(s, "walk") || !strcmp(s, "walkword")))) {
    if (scheme.stick && s[0] == 'a') return Str::copy(s[3] ? word("the stick") : NUB_);
    unsigned masks[4] = {scheme.aimL, scheme.aimU, scheme.aimR, scheme.aimD};
    std::string v; for (unsigned m : masks) if (m) v += button(m);
    return Str::copy(v.empty() ? word("NONE") : v.c_str());
  }
  if (!strcmp(s, "aim_up")) return Str::copy(word(faceWalk ? "WALK UP" : "AIM UP"));
  if (!strcmp(s, "aim_down")) return Str::copy(word(faceWalk ? "WALK DOWN" : "AIM DOWN"));
  if (!strcmp(s, "aim_left")) return Str::copy(word(faceWalk ? "WALK LEFT" : "AIM LEFT"));
  if (!strcmp(s, "aim_right")) return Str::copy(word(faceWalk ? "WALK RIGHT" : "AIM RIGHT"));
  if (!strcmp(s, "editlabel")) return Str::copy(word("EDIT CONTROLS"));
  if (!strcmp(s, "resetlabel")) return Str::copy(word("RESET DEFAULTS"));
  if (!strcmp(s, "none")) return Str::copy(word("NONE"));
  if (!strcmp(s, "backword")) return Str::copy(word("BACK"));
  if (!strcmp(s, "editword")) return Str::copy(word("EDIT"));
  if (!strcmp(s, "clearword")) return Str::copy(word("CLEAR"));
  if (!strcmp(s, "toggleword")) return Str::copy(word("TOGGLE"));
  if (!strcmp(s, "acthead")) return Str::copy(word("ACTION"));
  if (!strcmp(s, "btnhead")) return Str::copy(word("BUTTONS"));
  if (!strcmp(s, "act_fire")) return Str::copy(word("ATTACK"));
  if (!strcmp(s, "act_pick")) return Str::copy(word("PICK UP"));
  if (!strcmp(s, "act_look")) return Str::copy(word("LOOK"));
  if (!strcmp(s, "act_lock")) return Str::copy(word("LOCK"));
  if (!strcmp(s, "act_finish")) return Str::copy(word("FINISH ENEMY"));
  if (!strcmp(s, "name")) return layoutPresetName(padLayout);
  if (!strcmp(s, "walk")) return Str::copy(padWalk ? PAD_ : NUB_);
  if (!strcmp(s, "walkword")) return Str::copy(word(padWalk ? "the D-pad" : "the stick"));
  if (!strcmp(s, "attack")) { std::string v = button(scheme.btnFire); return Str::copy(v.c_str()); }
  if (!strcmp(s, "btn_attack")) { std::string v = button(scheme.btnFire); return Str::copy(v.c_str()); }
  if (!strcmp(s, "btn_pick")) { std::string v = button(scheme.btnPick); return Str::copy(v.c_str()); }
  if (!strcmp(s, "btn_lock")) { std::string v = bindText(scheme.btnLock, layout, P_UP, NUP_); return Str::copy(v.c_str()); }
  if (!strcmp(s, "btn_aim")) { std::string v = button(scheme.hold ? scheme.btnPick : scheme.btnLook); return Str::copy(v.c_str()); }
  if (!strcmp(s, "pick")) { std::string v = scheme.hold ? tap(word("Tap"), button(scheme.btnPick)) : button(scheme.btnPick); return Str::copy(v.c_str()); }
  if (!strcmp(s, "Pick")) { std::string v = scheme.hold ? tap(word("Tap"), button(scheme.btnPick)) : tap(word("Press"), button(scheme.btnPick)); return Str::copy(v.c_str()); }
  if (!strcmp(s, "pickdo")) { std::string v = scheme.hold ? tap(word("tap"), button(scheme.btnPick)) : tap(word("press"), button(scheme.btnPick)); return Str::copy(v.c_str()); }
  if (!strcmp(s, "pickby")) return Str::copy(scheme.hold ? "By tapping" : "By pressing");
  if (!strcmp(s, "look")) { std::string v = scheme.hold ? tap(word("Hold"), button(scheme.btnPick)) : button(scheme.btnLook); return Str::copy(v.c_str()); }
  if (!strcmp(s, "lookdo")) { std::string v = scheme.hold ? tap(word("Hold"), button(scheme.btnPick)) : tap(word("Use"), button(scheme.btnLook)); return Str::copy(v.c_str()); }
  if (!strcmp(s, "lock") || !strcmp(s, "lockpage")) { std::string v = tap(word(scheme.lock ? "Tap" : "Hold"), bindText(scheme.btnLock, layout, P_UP, NUP_)); return Str::copy(v.c_str()); }
  if (!strcmp(s, "lockdo")) { std::string v = tap(word(scheme.lock ? "tap" : "press"), bindText(scheme.btnLock, layout, P_UP, NUP_)); return Str::copy(v.c_str()); }
  if (!strcmp(s, "skip")) { std::string v = tap(word("Hold"), button(scheme.btnPick)); return Str::copy(v.c_str()); }
  if (!strcmp(s, "finish")) {
    std::string fin = bindText(scheme.btnFinish, layout, P_DOWN, NDOWN_);
    if (!scheme.finish) return Str::copy(fin.c_str());
    std::string f = button(scheme.btnFire); return Str::copy((f == fin ? f : f + " " + word("or") + " " + fin).c_str());
  }
  if (!strcmp(s, "shield")) { std::string v = bindText(scheme.btnFinish, layout, P_DOWN, NDOWN_); return Str::copy(v.c_str()); }
  rt_warn("no such prompt"); return Str("?");
}
float layout_now() { return padLayout; }
Str layoutPresetName(int layout) {
  if (layoutCustom(layout)) {
    if (const char* n = layoutCustomName(layout)) return Str::copy(n);
    int n = layout - LAYOUTS + 1; std::string v = std::string(word("CUSTOM")) + " " + std::to_string(n); return Str::copy(v.c_str());
  }
  int k = layout >= 0 && layout < LAYOUTS ? layout : MODERN;
  return Str::copy(word(NAMES[k]));
}
void layoutWrite() {
  std::string v; int l = padLayout;
  if (l >= 10) v += char('0' + l / 10);
  v += char('0' + l % 10); v += char('0' + padAssist);
  files["layout.dat"] = v; filesVer++;
}
float layout_set(float l, float a) {      // chosen on the page: kept with the progress
  int k = (int)l;
  if (k < 0 || k >= PRESETS || (k >= LAYOUTS && !layoutCustom(k))) k = ((k % LAYOUTS) + LAYOUTS) % LAYOUTS;
  padLayout = k; padAssist = a > 0; layoutWrite(); return 0;
}
float layout_step(float dir) {
  int k = layoutNext(padLayout, dir < 0 ? -1 : 1);
  return layout_set((float)k, (float)padAssist);
}
float layout_assist() { return padAssist; }
float layout_aim() {      // the other way to aim, for every layout. A file of its own: older versions read layout.dat
  padStick = !padStick; scheme.stick = padStick; files["aim.dat"] = padStick ? "1" : "0"; filesVer++; return padStick;
}
float layout_is_custom() { return layoutCustom(padLayout) ? 1.0f : 0.0f; }
bool layoutSaved() {
  if (auto a = files.find("aim.dat"); a != files.end()) padStick = a->second == "1";
  auto f = files.find("layout.dat"); if (f == files.end()) return false;
  const std::string& v = f->second; int l = -1, a = -1;
  if (v.size() == 3) l = (v[0] - '0') * 10 + (v[1] - '0'), a = v[2] - '0';
  else if (v.size() >= 2) l = v[0] - '0', a = v[1] - '0';
  if (l < 0 || l >= PRESETS || a < 0 || a > 1 || (l >= LAYOUTS && !layoutCustom(l))) return false;
  padLayout = l; padAssist = a; return true;
}
