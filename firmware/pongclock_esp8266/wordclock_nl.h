// Nederlandse woordklok: zet uur (0..23) en minuut om in regels van maximaal 12 tekens.
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#define WC_MAX_LINES 3
#define WC_LINE_LEN  12

// Geeft het aantal gebruikte regels terug (1..3).
static uint8_t wordclock_nl(int hour, int minute, char lines[WC_MAX_LINES][WC_LINE_LEN + 1]) {
  static const char *const num[15] = {
    "", "een", "twee", "drie", "vier", "vijf", "zes", "zeven", "acht", "negen",
    "tien", "elf", "twaalf", "dertien", "veertien" };

  int h = hour % 12; if (h == 0) h = 12;
  int next = h % 12 + 1;
  char text[48];

  if      (minute == 0)  snprintf(text, sizeof(text), "%s uur", num[h]);
  else if (minute < 15)  snprintf(text, sizeof(text), "%s over %s", num[minute], num[h]);
  else if (minute == 15) snprintf(text, sizeof(text), "kwart over %s", num[h]);
  else if (minute < 30)  snprintf(text, sizeof(text), "%s voor half %s", num[30 - minute], num[next]);
  else if (minute == 30) snprintf(text, sizeof(text), "half %s", num[next]);
  else if (minute < 45)  snprintf(text, sizeof(text), "%s over half %s", num[minute - 30], num[next]);
  else if (minute == 45) snprintf(text, sizeof(text), "kwart voor %s", num[next]);
  else                   snprintf(text, sizeof(text), "%s voor %s", num[60 - minute], num[next]);

  // woorden over de regels verdelen
  uint8_t n = 0;
  lines[0][0] = 0;
  for (char *w = strtok(text, " "); w; w = strtok(nullptr, " ")) {
    size_t used = strlen(lines[n]);
    if (used && used + 1 + strlen(w) > WC_LINE_LEN) {
      if (n + 1 >= WC_MAX_LINES) break;
      lines[++n][0] = 0;
      used = 0;
    }
    if (used) strcat(lines[n], " ");
    strncat(lines[n], w, WC_LINE_LEN - strlen(lines[n]));
  }
  return n + 1;
}
