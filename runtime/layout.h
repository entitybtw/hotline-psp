#pragma once
class Str;
enum { CLASSIC, MODERN, DPAD, LAYOUTS };      // CLASSIC: the first scheme. MODERN: L held looks ahead, R finishes, UP is a tap. DPAD: MODERN with stick and D-pad changed over, for a stick that drifts
extern int padLayout, padAssist;
bool layoutSaved();      // takes over the choice kept with the progress; false: there is none
void layoutWrite();      // writes layout.dat from the current layout, assist and language
Str prompt(const Str& k);       // what the chosen layout/bindings call a button or action
