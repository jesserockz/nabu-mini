#pragma once
#include <string>
// Which icon face to show for what was said (the STT text): the device never learns the intent HA matched, only
// the words, so this guesses from them. Polish and English. nullptr = no icon, keep the talking face.
// ponytail: substring matching; a grammar if it misfires too often.
inline const char *intent_face_for(std::string t) {
  for (auto &c : t) if (c >= 'A' && c <= 'Z') c += 32;  // ASCII only: Polish letters are lowercase from STT anyway
  auto has = [&](std::initializer_list<const char *> ws) { for (auto w : ws) if (t.find(w) != std::string::npos) return true; return false; };
  bool off = has({"wyłącz", "wylacz", "zgaś", "zgas", "wygaś", "off"});
  bool open = has({"otw", "open", "odblokuj", "unlock", "podnieś", "podnies", "raise", " up"});
  if (has({"minutnik", "timer", "odlicz", "alarm", "stoper"})) return nullptr;                      // timers have their own face
  if (has({"nieważne", "niewazne", "nevermind", "never mind", "anuluj", "cancel"})) return "ok";
  if (has({"głośn", "glosn", "cisz", "volume", "louder", "quieter", "mute", "wycisz"}))
    return has({"cisz", "quieter", "mute", "zmniejsz", "down", "wycisz"}) ? "volume_down" : "volume_up";
  if (has({"jasn", "ściemn", "sciemn", "przyciemn", "bright", "dim"})) return "brightness";
  if (has({"kolor", "colour", "color", "barw"})) return "color";
  if (has({"temperatur", "stopni", "degree", "thermostat", "termostat", "ogrzew", "heating", "klimatyz", "air con"})) return "temperature";
  if (has({"pogod", "weather", "forecast", "prognoz"})) return "weather";
  if (has({"godzin", "what time", "jaki dzień", "jaki dzien", "jaka data", "what day", "what's the date", "date"})) return "clock";
  if (has({"odkurz", "vacuum", "sprząt", "sprzat"})) return "vacuum";
  if (has({"list", "zakup", "shopping"}) && has({"dodaj", "add", "wpisz", "put"})) return "list";
  if (has({"pauz", "wstrzymaj", "pause", "stop music", "zatrzymaj muzyk"})) return "media_pause";
  if (has({"następn", "nastepn", "next", "skip", "pomiń", "pomin"})) return "media_next";
  if (has({"poprzedni", "previous"})) return "media_prev";
  if (has({"odtw", "puść", "pusc", "play", "muzyk", "music", "wznów", "wznow", "resume", "kontynuuj"})) return "media_play";
  if (has({"wentylator", "wiatrak", " fan", "fan "}) || t.rfind("fan", 0) == 0) return off ? "fan_off" : "fan_on";
  if (has({"rolet", "żaluzj", "zaluzj", "zasłon", "zaslon", "bram", "garaż", "garaz", "garage", "blind", "curtain", "shade", "cover", "shutter", "gate"}))
    return has({"zamknij", "close", "opuść", "opusc", "lower", "down", "zasuń", "zasun", "zasłoń", "zaslon"}) ? "cover_down" : "cover_up";
  if (has({"drzwi", "door", "lock", "blokuj", "zamek", "zamknij", "zamkn", "close"})) return open ? "lock_open" : "lock_closed";
  if (has({"scen", "aktywuj", "activate"})) return "scene";
  if (has({"światł", "swiatl", "lamp", "light", "zapal", "zgaś", "zgas", "oświetl", "oswietl"})) return off ? "light_off" : "light_on";
  if (has({"włącz", "wlacz", "turn on", "switch on", "gniazdk", "wtyczk", "switch", "plug", "przełącz", "turn", "uruchom", "start"}) || off)
    return off ? "switch_off" : "switch_on";
  return nullptr;
}
