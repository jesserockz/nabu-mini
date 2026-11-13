// c++ -std=c++17 -I. test/intent_faces_test.cpp -o /tmp/intent_test && /tmp/intent_test
#include "intent_faces.h"
#include <cassert>
#include <cstdio>
#include <cstring>
static void eq(const char *said, const char *want) {
  const char *got = intent_face_for(said);
  if ((got == nullptr) != (want == nullptr) || (got && strcmp(got, want))) { printf("FAIL %s -> %s (want %s)\n", said, got ? got : "null", want ? want : "null"); exit(1); }
}
int main() {
  eq("Włącz światło w salonie", "light_on");  eq("Wyłącz światła", "light_off");  eq("zgaś lampę", "light_off");
  eq("Turn on the kitchen light", "light_on");  eq("turn off the lights", "light_off");
  eq("Włącz wentylator", "fan_on");  eq("turn off the fan", "fan_off");  eq("włącz gniazdko", "switch_on");  eq("wyłącz telewizor", "switch_off");
  eq("Otwórz rolety", "cover_up");  eq("zamknij rolety", "cover_down");  eq("close the garage door", "cover_down");  eq("open the blinds", "cover_up");
  eq("Zamknij drzwi", "lock_closed");  eq("odblokuj drzwi wejściowe", "lock_open");  eq("lock the front door", "lock_closed");  eq("unlock the door", "lock_open");
  eq("Aktywuj scenę film", "scene");  eq("activate movie scene", "scene");
  eq("Włącz muzykę", "media_play");  eq("pauza", "media_pause");  eq("następny utwór", "media_next");  eq("previous track", "media_prev");  eq("resume", "media_play");
  eq("Głośniej", "volume_up");  eq("ciszej", "volume_down");  eq("set the volume to 50", "volume_up");  eq("wycisz", "volume_down");
  eq("ustaw jasność na 50 procent", "brightness");  eq("dim the lights", "brightness");  eq("zmień kolor na czerwony", "color");
  eq("ustaw temperaturę na 21 stopni", "temperature");  eq("jaka jest pogoda", "weather");  eq("Która jest godzina", "clock");  eq("what time is it", "clock");
  eq("odkurz salon", "vacuum");  eq("Dodaj mleko do listy zakupów", "list");  eq("add eggs to my shopping list", "list");
  eq("nieważne", "ok");  eq("ustaw minutnik na 5 minut", nullptr);  eq("set a timer for 2 hours", nullptr);  eq("opowiedz żart", nullptr);
  puts("ok"); return 0;
}
