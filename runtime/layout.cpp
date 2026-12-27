// The button layouts the player can choose on the Controls page, and what each one calls its buttons. Everything that names a button asks here (prompt("...") in tools/project.py): the page, the tutorial, the hints during play
#include "engine.h"
#include "lang.h"
#include "layout.h"
#include "rt.h"
#include <map>
#include <string>
int padLayout = CLASSIC, padAssist = 0;      // recordings and tests start like this; the PSP starts with MODERN and the assist (psp_main.cpp)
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
static const char* const NAMES[LAYOUTS] = {"Classic", "Modern", "D-Pad"};
struct WordRow { const char* en; const char* fr; const char* pt; const char* es; const char* ru; const char* de; const char* pl; const char* it; const char* ja; };
static const WordRow WORDS[] = {
  {"Classic", "Classique", "Clássico", "Clásico", "Классика", "Klassisch", "Klasyczny", "Classico", "クラシック"},
  {"Modern", "Moderne", "Moderno", "Moderno", "Современный", "Modern", "Nowoczesny", "Moderno", "モダン"},
  {"D-Pad", "Croix", "Direcional", "Cruceta", "Крестовина", "Steuerkreuz", "Krzyżak", "Croce", "Dパッド"},
  {"the stick", "le stick", "o analógico", "el stick", "стик", "der Stick", "gałka", "la levetta", "スティック"},
  {"the D-pad", "la croix", "o direcional", "la cruceta", "крестовина", "das Steuerkreuz", "krzyżak", "la croce", "Dパッド"},
  {"Tap", "Appuie sur", "Toque em", "Pulsa", "Нажми", "Tippe", "Naciśnij", "Tocca", "タップ"},
  {"Hold", "Maintiens", "Segure", "Mantén", "Держи", "Halte", "Przytrzymaj", "Tieni", "長押し"},
  {"Press", "Appuie sur", "Pressione", "Pulsa", "Нажми", "Drücke", "Wciśnij", "Premi", "押す"},
  {"tap", "appuie sur", "toque em", "pulsa", "нажми", "tippe", "naciśnij", "tocca", "タップ"},
  {"press", "appuie sur", "pressione", "pulsa", "нажми", "drücke", "wciśnij", "premi", "押す"},
  {"Use", "Utilise", "Use", "Usa", "Используй", "Benutze", "Użyj", "Usa", "使う"},
  {"or", "ou", "ou", "o", "или", "oder", "lub", "o", "または"},
  {"CUSTOM", "PERSO", "PERSONALIZADO", "PERSONALIZADO", "СВОЙ", "EIGEN", "WŁASNY", "PERSONALIZZATO", "カスタム"},
  {"NEW PRESET", "NOUVEAU", "NOVO PRESET", "NUEVO PRESET", "НОВЫЙ ПРЕСЕТ", "NEUE VORGABE", "NOWY PRESET", "NUOVO PRESET", "新規プリセット"},
  {"DELETE PRESET", "SUPPRIMER PRESET", "EXCLUIR PRESET", "BORRAR PRESET", "УДАЛИТЬ ПРЕСЕТ", "PRESET LÖSCHEN", "USUŃ PRESET", "ELIMINA PRESET", "プリセットを削除"},
  {"PRESS SELECT AGAIN", "APPUIE ENCORE SELECT", "PRESSIONE SELECT DE NOVO", "PULSA SELECT OTRA VEZ", "НАЖМИ SELECT ЕЩЁ РАЗ", "SELECT NOCHMAL DRÜCKEN", "NACIŚNIJ SELECT PONOWNIE", "PREMI ANCORA SELECT", "もう一度SELECT"},
  {"AIM ASSIST", "AIDE VISÉE", "AJUDA DE MIRA", "AYUDA DE PUNTERÍA", "ПОМОЩЬ ПРИЦЕЛА", "ZIELHILFE", "POMOC CELOWANIA", "AIUTO MIRA", "エイムアシスト"},
  {"NONE", "AUCUN", "NENHUM", "NINGUNO", "НЕТ", "KEINE", "BRAK", "NESSUNO", "なし"},
  {"EDIT CONTROLS", "MODIFIER COMMANDES", "EDITAR CONTROLES", "EDITAR CONTROLES", "НАСТРОИТЬ УПРАВЛЕНИЕ", "STEUERUNG ÄNDERN", "EDYTUJ STEROWANIE", "MODIFICA COMANDI", "操作方法を編集"},
  {"RESET DEFAULTS", "VALEURS PAR DÉFAUT", "RESTAURAR", "RESTABLECER", "СБРОСИТЬ", "ZURÜCKSETZEN", "PRZYWRÓĆ DOMYŚLNE", "RIPRISTINA", "初期化"},
  {"AIM UP", "VISER HAUT", "MIRAR CIMA", "APUNTAR ARRIBA", "ПРИЦЕЛ ВВЕРХ", "ZIELEN OBEN", "CELUJ GÓRA", "MIRA SU", "上を狙う"},
  {"AIM DOWN", "VISER BAS", "MIRAR BAIXO", "APUNTAR ABAJO", "ПРИЦЕЛ ВНИЗ", "ZIELEN UNTEN", "CELUJ DÓŁ", "MIRA GIÙ", "下を狙う"},
  {"AIM LEFT", "VISER GAUCHE", "MIRAR ESQ.", "APUNTAR IZQ.", "ПРИЦЕЛ ВЛЕВО", "ZIELEN LINKS", "CELUJ LEWO", "MIRA SINISTRA", "左を狙う"},
  {"AIM RIGHT", "VISER DROITE", "MIRAR DIR.", "APUNTAR DER.", "ПРИЦЕЛ ВПРАВО", "ZIELEN RECHTS", "CELUJ PRAWO", "MIRA DESTRA", "右を狙う"},
  {"BACK", "RETOUR", "VOLTAR", "ATRÁS", "НАЗАД", "ZURÜCK", "WSTECZ", "INDIETRO", "戻る"},
  {"EDIT", "MODIFIER", "EDITAR", "EDITAR", "ИЗМЕНИТЬ", "ÄNDERN", "EDYTUJ", "MODIFICA", "編集"},
  {"CLEAR", "EFFACER", "LIMPAR", "BORRAR", "ОЧИСТИТЬ", "LEEREN", "WYCZYŚĆ", "CANCELLA", "クリア"},
  {"TOGGLE", "BASCULER", "ALTERNAR", "CAMBIAR", "ПЕРЕКЛЮЧИТЬ", "UMSCHALTEN", "PRZEŁĄCZ", "ALTERNA", "切り替え"},
  {"ACTION", "ACTION", "AÇÃO", "ACCIÓN", "ДЕЙСТВИЕ", "AKTION", "AKCJA", "AZIONE", "アクション"},
  {"BUTTONS", "BOUTONS", "BOTÕES", "BOTONES", "КНОПКИ", "TASTEN", "PRZYCISKI", "TASTI", "ボタン"},
  {"ATTACK", "ATTAQUER", "ATACAR", "ATACAR", "АТАКА", "ANGRIFF", "ATAK", "ATTACCO", "攻撃"},
  {"PICK UP", "RAMASSER", "PEGAR", "RECOGER", "ПОДОБРАТЬ", "AUFHEBEN", "PODNIEŚ", "RACCOGLI", "拾う"},
  {"LOOK", "REGARDER", "OLHAR", "MIRAR", "СМОТРЕТЬ", "SCHAUEN", "SPÓJRZ", "GUARDA", "見る"},
  {"LOCK", "VERROUILLER", "TRAVAR", "FIJAR", "ЗАХВАТ", "ZIELEN", "BLOKUJ", "BLOCCA", "ロック"},
  {"FINISH ENEMY", "ACHEVER", "FINALIZAR", "REMATE", "ПРИКОНЧИТЬ ВРАГА", "BESIEGEN", "DOBIJ", "FINISCI", "とどめ"},
  {"LANGUAGE", "LANGUE", "IDIOMA", "IDIOMA", "ЯЗЫК", "SPRACHE", "JĘZYK", "LINGUA", "言語"},
  {"RENAME", "RENOMMER", "RENOMEAR", "RENOMBRAR", "ПЕРЕИМЕНОВАТЬ", "UMBENENNEN", "ZMIEŃ NAZWĘ", "RINOMINA", "名前を変更"},
  {"WALK", "MARCHER", "ANDAR", "CAMINAR", "ИДТИ", "GEHEN", "PORUSZANIE SIĘ", "CAMMINA", "歩く"},
  {"AIM", "VISER", "MIRAR", "APUNTAR", "ЦЕЛЬ", "ZIELEN", "CELOWANIE", "MIRA", "照準"},
  {"TAKE/THROW", "PRENDRE/LANCER", "PEGAR/ARREMESSAR", "TOMAR/LANZAR", "ВЗЯТЬ/БРОСИТЬ", "NEHMEN/WERFEN", "WEŹ/RZUĆ", "PRENDI/LANCIA", "取る/投げる"},
  {"LOOK AHEAD", "REGARDER DEVANT", "OLHAR À FRENTE", "MIRAR AL FRENTE", "СМОТРЕТЬ ВПЕРЁД", "NACH VORN SCHAUEN", "SPÓJRZ PRZED SIEBIE", "GUARDA AVANTI", "前方を見る"},
  {"LOCK ON", "VERROUILLER", "TRAVAR", "FIJAR", "ЗАХВАТ", "ZIELEN", "BLOKUJ", "BLOCCA", "ロックオン"},
  {"FINISH", "ACHEVER", "FINALIZAR", "REMATE", "ДОБИТЬ", "BESIEGEN", "DOBIJ", "FINISCI", "とどめ"},
  {"HUMAN SHIELD", "BOUCLIER HUMAIN", "ESCUDO HUMANO", "ESCUDO HUMANO", "ЧЕЛОВЕК-ЩИТ", "MENSCHLICHER SCHILD", "LUDZKA TARCZA", "SCUDO UMANO", "人間の盾"},
  {"PAUSE", "PAUSE", "PAUSA", "PAUSA", "ПАУЗА", "PAUSE", "PAUZA", "PAUSA", "ポーズ"},
  {"RETRY", "RÉESSAYER", "TENTAR NOVAMENTE", "REINTENTAR", "ПОВТОРИТЬ", "WIEDERHOLEN", "PONÓW", "RIPROVA", "リトライ"},
  {"TALK", "PARLER", "FALAR", "HABLAR", "ГОВОРИТЬ", "REDEN", "ROZMOWA", "PARLA", "話す"},
  {"SKIP TALK", "PASSER", "PULAR", "SALTAR", "ПРОПУСТИТЬ", "ÜBERSPRINGEN", "POMIŃ", "SALTA", "スキップ"},
  {"LOCKED", "NON DISPONIBLE", "TRANCADO", "BLOQUEADO", "ЗАБЛОКИРОВАНО", "GESPERRT", "ZABLOKOWANE", "BLOCCATO", "ロック中"},
  {"TO PROCEED!", "POUR CONTINUER", "PARA CONTINUAR", "PARA CONTINUAR", "ПРОДОЛЖИТЬ", "WEITER", "DALEJ", "PER CONTINUARE", "続ける"},
  {"I think I know what you", "Je crois savoir ce que tu", "Acho que sei o que você", "Creo que sé lo que", "Кажется, я знаю, чего", "Ich glaube, ich weiß, was", "Chyba wiem, czego", "Credo di sapere cosa", "何が欲しいか"},
  {"want... One moment.", "veux... Un instant.", "quer... Um momento.", "quieres... Un momento.", "ты хочешь... Секундочку.", "du willst... Einen Moment.", "chcesz... Chwileczkę.", "vuoi... Un momento.", "わかった…ちょっと待って。"},
  {"Controls", "Commandes", "Controles", "Controles", "УПРАВЛЕНИЕ", "Steuerung", "Sterowanie", "Comandi", "操作方法"},
};
static const char* word(const char* en) {
  const char* c = langCode(langNowIndex()); const WordRow* w = nullptr;
  for (auto& q : WORDS) if (!strcmp(q.en, en)) { w = &q; break; }
  if (!w) return en;
  if (!strcmp(c, "fr")) return w->fr; if (!strcmp(c, "pt")) return w->pt; if (!strcmp(c, "es")) return w->es;
  if (!strcmp(c, "ru")) return w->ru; if (!strcmp(c, "de")) return w->de; if (!strcmp(c, "pl")) return w->pl;
  if (!strcmp(c, "it")) return w->it; if (!strcmp(c, "ja")) return w->ja; return w->en;
}
Str prompt(const Str& k) {
  const char* s = k.c(); const int layout = padLayout >= 0 && padLayout < LAYOUTS ? padLayout : CLASSIC;
  const bool padWalk = layout == DPAD;
  auto tap = [](const char* w, const std::string& b) { return std::string(w) + " " + b; };
  if (!strcmp(s, "assist")) return padAssist ? locS(1503, "ON") : locS(1504, "OFF");
  if (!strcmp(s, "assistlabel")) return Str::copy(word("AIM ASSIST"));
  if (!strcmp(s, "language")) return Str::copy(word("LANGUAGE"));
  if (!strcmp(s, "controls")) return Str::copy(word("Controls"));
  if (!strcmp(s, "backword")) return Str::copy(word("BACK"));
  if (!strcmp(s, "walkname")) return Str::copy(word("WALK"));
  if (!strcmp(s, "aimname")) return Str::copy(word("AIM"));
  if (!strcmp(s, "attackname")) return Str::copy(word("ATTACK"));
  if (!strcmp(s, "takethrow")) return Str::copy(word("TAKE/THROW"));
  if (!strcmp(s, "lookahead")) return Str::copy(word("LOOK AHEAD"));
  if (!strcmp(s, "lockon")) return Str::copy(word("LOCK ON"));
  if (!strcmp(s, "finishname")) return Str::copy(word("FINISH"));
  if (!strcmp(s, "shieldname")) return Str::copy(word("HUMAN SHIELD"));
  if (!strcmp(s, "pausename")) return Str::copy(word("PAUSE"));
  if (!strcmp(s, "retryname")) return Str::copy(word("RETRY"));
  if (!strcmp(s, "talkname")) return Str::copy(word("TALK"));
  if (!strcmp(s, "skiptalkname")) return Str::copy(word("SKIP TALK"));
  if (!strcmp(s, "locked")) return Str::copy(word("LOCKED"));
  if (!strcmp(s, "name")) {
    const char* nm = layout == CLASSIC ? "Classic" : layout == MODERN ? "Modern" : "D-Pad";
    return Str::copy(word(nm));
  }
  if (!strcmp(s, "walk")) return Str::copy(padWalk ? PAD_ : NUB_);
  if (!strcmp(s, "walkword")) return Str::copy(word(padWalk ? "the D-pad" : "the stick"));
  if (!strcmp(s, "aim")) { std::string v = std::string(SQ_) + TRI_ + O_ + X_; return Str::copy(v.c_str()); }
  if (!strcmp(s, "proceed")) return Str::copy((std::string(X_) + " " + word("TO PROCEED!")).c_str());
  if (!strcmp(s, "barline1")) return Str::copy(word("I think I know what you"));
  if (!strcmp(s, "barline2")) return Str::copy(word("want... One moment."));
  if (!strcmp(s, "attack") || !strcmp(s, "btn_attack")) return Str::copy(R_);
  if (!strcmp(s, "btn_pick")) return Str::copy(L_);
  if (!strcmp(s, "btn_lock")) return Str::copy(layout == DPAD ? NUP_ : UP_);
  if (!strcmp(s, "btn_aim")) { std::string v = layout == CLASSIC ? std::string(SQ_) + TRI_ + O_ + X_ : L_; return Str::copy(v.c_str()); }
  if (!strcmp(s, "pick")) { std::string v = layout == CLASSIC ? L_ : tap(word("Tap"), L_); return Str::copy(v.c_str()); }
  if (!strcmp(s, "Pick")) { std::string v = layout == CLASSIC ? tap(word("Press"), L_) : tap(word("Tap"), L_); return Str::copy(v.c_str()); }
  if (!strcmp(s, "pickdo")) return Str::copy((layout == CLASSIC ? tap(word("press"), L_) : tap(word("tap"), L_)).c_str());
  if (!strcmp(s, "pickby")) return Str::copy(layout == CLASSIC ? "By pressing" : "By tapping");
  if (!strcmp(s, "look")) { std::string v = layout == CLASSIC ? LEFT_ : tap(word("Hold"), L_); return Str::copy(v.c_str()); }
  if (!strcmp(s, "lookdo")) { std::string v = layout == CLASSIC ? std::string(word("Use")) + " " + LEFT_ : tap(word("Hold"), L_); return Str::copy(v.c_str()); }
  if (!strcmp(s, "lock") || !strcmp(s, "lockpage")) {
    if (layout == CLASSIC) return Str::copy(!strcmp(s, "lock") ? UP_ : (std::string(word("Hold")) + " " + UP_).c_str());
    return Str::copy(tap(word("Tap"), layout == DPAD ? NUP_ : UP_).c_str());
  }
  if (!strcmp(s, "lockdo")) return Str::copy(layout == CLASSIC ? word("press") : word("tap"));
  if (!strcmp(s, "finish")) {
    if (layout == CLASSIC) return Str::copy(DOWN_);
    std::string v = std::string(R_) + " " + word("or") + " " + (layout == DPAD ? NDOWN_ : DOWN_);
    return Str::copy(v.c_str());
  }
  if (!strcmp(s, "shield")) return Str::copy(layout == DPAD ? NDOWN_ : DOWN_);
  if (!strcmp(s, "skip")) return Str::copy(tap(word("Hold"), L_).c_str());
  if (!strcmp(s, "none")) return Str::copy(word("NONE"));
  rt_warn("no such prompt"); return Str("?");
}
float layout_now() { return padLayout; }
void layoutWrite() {
  std::string v; int l = padLayout;
  if (l >= 10) v += char('0' + l / 10);
  v += char('0' + l % 10); v += char('0' + padAssist); v += char('0' + langNowIndex());
  files["layout.dat"] = v; filesVer++;
}
float layout_set(float l, float a) {      // chosen on the page: kept with the progress
  int k = (int)l; if (k < 0 || k >= LAYOUTS) k = ((k % LAYOUTS) + LAYOUTS) % LAYOUTS;
  padLayout = k; padAssist = a > 0; layoutWrite(); return 0;
}
float layout_assist() { return padAssist; }
bool layoutSaved() {
  auto f = files.find("layout.dat"); if (f == files.end()) return false;
  const std::string& v = f->second; int l = -1, a = -1, g = -1;
  if (v.size() == 4) l = (v[0] - '0') * 10 + (v[1] - '0'), a = v[2] - '0', g = v[3] - '0';
  else if (v.size() >= 3) l = v[0] - '0', a = v[1] - '0', g = v[2] - '0';
  if (l < 0 || l >= LAYOUTS || a < 0 || a > 1 || g < 0) return false;
  if (g >= langCount()) g = 0; padLayout = l; padAssist = a; langSetIndex(g); return true;
}
