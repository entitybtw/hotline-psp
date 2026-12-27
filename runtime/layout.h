#pragma once
class Str;
enum {
  CLASSIC,
  MODERN,
  DPAD,
  LAYOUTS
}; // CLASSIC: the first scheme. MODERN: the PSP demo's main preset with walking on the analog stick (stick walks in any
   // direction; D-pad aims; Cross executes/interacts; Circle skips; Square holds aim; Triangle locks; L picks
   // up/throws; R attacks). DPAD: the older Modern layout with stick and D-pad changed over, for a stick that drifts
enum {
  CUSTOM_MAX = 8,
  PRESETS = LAYOUTS + CUSTOM_MAX
}; // additional control presets made in the editor, kept with the save
extern int padLayout, padAssist;
int layoutBase(int layout);               // built-in layout whose tuning a custom preset uses
int layoutNext(int from, int dir);        // next selectable preset (skips unused custom presets, wraps)
bool layoutCustom(int layout);            // layout is a created custom preset
const char* layoutCustomName(int layout); // name given to a custom preset, or null
bool layoutSaved();                       // takes over the choice kept with the progress; false: there is none
void layoutWrite();                       // writes layout.dat from the current layout, assist and language
Str layoutPresetName(int layout);         // name shown for a built-in or custom preset
Str prompt(const Str& k);                 // what the chosen layout/bindings call a button or action
Str layoutButtonText(unsigned mask);      // button pictures/names for a binding mask
float layout_is_custom();                 // current layout/preset is a custom preset made in the editor
