// Tuner's look: Dot (ui/dot), shared with Kino and Musicdisk. Menus and lists are glass cards on Tuner's evening
// ground (TUNER_THEME), or over the live channel (the picture under a 70% scrim, Dot's Night scheme). The accent is the
// one colour: the channel that is on. The TV engine's own screens (no signal, searching, retrying) and the stats are drawn here too.
#include <math.h>
#include "ui.h"
#include "tv.h"
#include "store.h"
#include "dot.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

// The screen is the device's own: Brick 1024x768, Smart Pro 1280x720 (dot_screen_detect in main).
#define W DOT_W
#define H DOT_H
#define PITCH (DOT_ROW_H + 12)
#define ROWS ((DOT_CONTENT_BOTTOM - 96 + 12) / PITCH)   // list rows inside the content band: Brick 5 (to 624), Smart Pro 4 (to 516)
#define CW DOT_CONTENT_W           // a card's or row's width: CW / 1200
#define IN (DOT_CONTENT_W - 60)    // 30 px inside a card: IN / 1140
#define RIGHT (DOT_W - DOT_MARGIN) // the content's right edge: 984 / 1240
// Tuner's ground and accent: broadcast blue (ground hi, mid, lo; accent). The one place to change Tuner's colours.
static const DotTheme TUNER_THEME = DOT_THEME_TUNER;   // teal
#define ACCENT TUNER_THEME.accent
static SDL_Renderer *ren;
static Dot *D;
static Theme T_DOT;
static int still;       // screenshots: no blinking
static int band_top = 10000;   // where the watch band's top is now (below the screen when it's down): subtitles sit above it

int themes_init(SDL_Renderer *r, const char *pak_dir) {
  ren = r;
  char p[700]; snprintf(p, sizeof p, "%s/fonts", pak_dir);
  if (!(D = dot_init(r, p, ACCENT))) { fprintf(stderr, "fonts in %s: %s\n", p, SDL_GetError()); return -1; }
  dot_set_theme(D, &TUNER_THEME);
  T_DOT.list_rows = ROWS;
  return 0;
}
void themes_still(int on) { still = on; dot_set_still(D, on); }
static int scrolling;   // a focused row's name was too long for it (dot_row scrolls it)
void ui_frame(void) { scrolling = 0; dot_frame(D); }
int ui_scrolling(void) { return scrolling; }

static void clock_str(char *b, size_t n, const char *fmt) { time_t t = time(NULL); strftime(b, n, fmt, localtime(&t)); }
static void hhmm(char *b, size_t n, time_t t) { strftime(b, n, "%H:%M", localtime(&t)); }

// "A Watch" -> key "A", text "Watch"; "L2/R2" -> "L2 R2". Empty hints are left out.
static void dock_from(const char *const hints[4]) {
  static char keys[4][16]; DotHint h[4]; int n = 0;
  for (int i = 0; i < 4; i++) {
    if (!hints[i] || !hints[i][0]) continue;
    const char *sp = strchr(hints[i], ' ');
    snprintf(keys[n], sizeof keys[n], "%.*s", sp ? (int)(sp - hints[i]) : (int)strlen(hints[i]), hints[i]);
    for (char *q = keys[n]; *q; q++) if (*q == '/') *q = ' ';
    h[n] = (DotHint){ keys[n], sp ? sp + 1 : "" }; n++;
  }
  dot_dock(D, h, n);
}

// The ground: grey, or the channel playing behind the menu under the Night scrim.
static void ground(int tv_on) {
  dot_set_night(D, tv_on);
  if (tv_on) dot_scrim(D); else dot_ground(D);
}

static int view_top(const Page *p, int rows) {   // the first row shown, so the cursor is in view
  int t = p->top;
  if (p->cursor < t) t = p->cursor;
  if (p->cursor >= t + rows) t = p->cursor - rows + 1;
  return t < 0 ? 0 : t;
}

// s shortened with "…" (at a character boundary) so it is at most maxw wide in that style.
static void fit(char *out, size_t n, int style, const char *s, int maxw) {
  snprintf(out, n, "%s", s);
  size_t len = strlen(out);
  while (len > 1 && dot_text_w(D, style, out) > maxw) {
    do len--; while (len > 1 && ((unsigned char)s[len] & 0xc0) == 0x80);
    snprintf(out, n, "%.*s…", (int)len, s);
  }
}

// Text over up to `lines` lines of maxw, broken at spaces (the last line cut with "…"); returns the lines used.
// draw 0: only counts them.
static int wrap(int draw, int style, const char *s, int x, int y, Uint32 rgb, int maxw, int lines) {
  int lh = dot_line_h(D, style), used = 0;
  while (*s && used < lines) {
    while (*s == ' ') s++;
    size_t best = 0;
    if (used < lines - 1)
      for (size_t i = 0; ; i++) {   // the longest run up to a space that fits
        if (s[i] == ' ' || !s[i]) {
          char part[256]; snprintf(part, sizeof part, "%.*s", (int)i, s);
          if (dot_text_w(D, style, part) > maxw) break;
          best = i;
          if (!s[i]) break;
        }
      }
    if (!best) { if (draw) dot_text(D, style, s, x, y + used * lh, rgb, DOT_LEFT, maxw); return used + 1; }
    char part[256]; snprintf(part, sizeof part, "%.*s", (int)best, s);
    if (draw) dot_text(D, style, part, x, y + used * lh, rgb, DOT_LEFT, maxw);
    s += best; used++;
  }
  return used;
}
static int text_wrap(int style, const char *s, int x, int y, Uint32 rgb, int maxw, int lines) {
  return wrap(1, style, s, x, y, rgb, maxw, lines);
}

// A card with a title and a line or two under it, 30 px inside.
static void message_card(const char *title, const char *body) {
  dot_card(D, 40, 96, CW, 186);
  dot_text(D, DOT_TITLE, title, 70, 126, DOT_TEXT, DOT_LEFT, IN);
  if (body && *body) text_wrap(DOT_BODY_S, body, 70, 180, DOT_LABEL, IN, 2);
}

// A channel's logo in the row's icon well (DOT_WELL, 56 px), when it has arrived; the TV icon until then. The well is
// painted over the icon (solid, then the glass well's light tint), and the logo fits 48 x 40 inside its circle.
static void logo_in_well(SDL_Texture *t, int y, int sel) {
  int cx = 40 + 16 + DOT_WELL / 2, cy = y + DOT_ROW_H / 2;
  dot_circle(D, cx, cy, DOT_WELL / 2, sel ? DOT_INK : DOT_RAISED);
  if (!sel) dot_rect(D, cx - DOT_WELL / 2, cy - DOT_WELL / 2, DOT_WELL, DOT_WELL, DOT_WELL / 2, 0xffffff, 26);
  int w, h; if (SDL_QueryTexture(t, NULL, NULL, &w, &h) != 0 || w <= 0 || h <= 0) return;
  double k = 48.0 / w < 40.0 / h ? 48.0 / w : 40.0 / h;
  SDL_Rect d = { cx - (int)(w * k) / 2, cy - (int)(h * k) / 2, (int)(w * k), (int)(h * k) };
  SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
  SDL_SetTextureAlphaMod(t, (Uint8)(dot_alpha(D) * 255));   // fades with its row (a peek)
  SDL_RenderCopy(ren, t, NULL, &d);
}

// Lists move the Dot way (dot_list): the rows slide, the highlight slides, the next row peeks out under the last and,
// scrolled down, the row before under the header (dot_page draws the header after the list), both fading.
typedef void (*RowFn)(const Page *p, int i, int y, int sel);
static RowFn row_fn;
static void row_cb(void *ud, int i, int y, int sel) { row_fn((const Page *)ud, i, y, sel); }
static void list_draw(const Page *p, int n, int rows, int peek, RowFn fn) {
  static DotList dl;
  unsigned key = (unsigned)p->kind * 31u + (unsigned)n;   // which list: its kind, title and length
  for (const char *c = p->title; *c; c++) key = key * 33u + (unsigned char)*c;
  row_fn = fn;
  dot_list(D, &dl, (int)key, n, rows, view_top(p, rows), p->cursor, 40, CW, (peek ? DOT_PEEK_BELOW : 0) | DOT_PEEK_ABOVE,
           row_cb, (void *)p);
}

// Whether dot_row will scroll this (focused) name: the room it has there, less what's at the row's right.
static void note_scroll(const char *name, int icon, const char *meta, int live, int fav) {
  int room = CW - 24 - (icon ? 16 + DOT_WELL + 18 : 24);
  if (meta && *meta) room -= dot_text_w(D, DOT_VALUE, meta) + 18;
  if (live) room -= 32;
  if (fav) room -= 38;
  if (dot_text_w(D, DOT_BODY, name) > room) scrolling = 1;
}
static const Channel *row_on;   // the channel playing (its row gets the live dot)
static void list_row(const Page *p, int i, int y, int sel) {
  if (p->nfill && (i < p->row0 || i >= p->row0 + p->nfill)) return;   // not filled (out of the window round the view)
  const Row *r = &p->rows[i - p->row0];
  char num[12]; snprintf(num, sizeof num, "%d", r->number);
  int live = row_on && i < p->nchs && p->chs[i] == row_on;
  if (sel) note_scroll(r->text, 1, num, live, r->fav);
  dot_row(D, 40, y, CW, DOT_I_TV, r->text, r->detail[0] ? r->detail : NULL, num, (sel ? DOT_FOCUS : 0) | (r->fav ? DOT_STAR : 0), live);
  if (r->logo) logo_in_well(r->logo, y, sel);
}
static void list_rows(const Page *p) {
  row_on = tv_state() != TV_OFF ? tv_channel() : NULL;
  list_draw(p, p->nrows, ROWS, 1, list_row);
}

static void guide_row(const Page *p, int i, int y, int sel) {
  Channel *c = p->chs[i];
  const Programme *cur, *next; now_next(c, p->at ? p->at : time(NULL), &cur, &next);
  char sub[220] = "No guide", num[12], t1[8], t2[8];
  if (cur) { hhmm(t1, sizeof t1, cur->start); hhmm(t2, sizeof t2, cur->stop); snprintf(sub, sizeof sub, "%s–%s  %s", t1, t2, cur->title); }
  snprintf(num, sizeof num, "%d", i + 1);
  if (sel) note_scroll(c->name, 0, num, row_on == c, is_fav(c->key));
  dot_row(D, 40, y, CW, 0, c->name, sub, num, (sel ? DOT_FOCUS : 0) | (is_fav(c->key) ? DOT_STAR : 0), row_on == c);
}
// The guide: when the selected channel has a next programme, it shows in a pill in the fifth row's place (4 rows).
static void guide_rows(const Page *p) {
  char l[200] = "";
  if (p->cursor >= 0 && p->cursor < p->nchs) {
    const Programme *cur, *next; now_next(p->chs[p->cursor], p->at ? p->at : time(NULL), &cur, &next);
    if (next) { char t[8], s[200]; hhmm(t, sizeof t, next->start); snprintf(s, sizeof s, "Next %s · %.150s", t, next->title); fit(l, sizeof l, DOT_UI, s, CW - 48); }
  }
  int rows = l[0] ? ROWS - 1 : ROWS;
  row_on = tv_state() != TV_OFF ? tv_channel() : NULL;
  list_draw(p, p->nchs, rows, !l[0], guide_row);
  if (l[0]) dot_pill(D, 40, 96 + rows * PITCH + (DOT_ROW_H - DOT_PILL_H) / 2, l, 0, 0, DOT_LEFT);
}

static void menu_row(const Page *p, int i, int y, int sel) {
  const Row *r = &p->rows[i - p->row0];
  if (sel) note_scroll(r->text, 0, p->kind != PAGE_CHECK && strlen(r->detail) <= 12 ? r->detail : NULL, 0, 0);
  if (p->kind == PAGE_CHECK) {
    dot_row(D, 40, y, CW, 0, r->text, r->detail[0] ? r->detail : NULL, NULL, sel ? DOT_FOCUS : 0, 0);
    dot_toggle(D, RIGHT - 24 - DOT_TOGGLE_W, y + (DOT_ROW_H - DOT_TOGGLE_H) / 2, r->checked, sel);
  } else {   // short values at the right; longer ones as a second line
    int shortv = r->detail[0] && strlen(r->detail) <= 12;
    dot_row(D, 40, y, CW, 0, r->text, r->detail[0] && !shortv ? r->detail : NULL, shortv ? r->detail : NULL, sel ? DOT_FOCUS : 0, 0);
  }
}
static void menu_rows(const Page *p, int rows) { list_draw(p, p->nrows, rows, rows == ROWS, menu_row); }   // (no peek under a help pill)

static void pin_page(const Page *p) {
  dot_header(D, p->title, NULL);
  dot_card(D, 40, 96, CW, 440);
  dot_text(D, DOT_TITLE, p->title, 70, 126, DOT_TEXT, DOT_LEFT, IN);
  int bw = 140, gap = 24, x0 = (W - (4 * bw + 3 * gap)) / 2;
  for (int i = 0; i < 4; i++) {
    int x = x0 + i * (bw + gap), sel = i == p->cursor;
    dot_rect(D, x, 230, bw, 180, 26, sel ? DOT_PAPER : DOT_RAISED, 255);
    char d[2] = { p->input[i] ? p->input[i] : '-', 0 };
    int lh = dot_line_h(D, DOT_DISPLAY_L);
    dot_text(D, DOT_DISPLAY_L, d, x + bw / 2, 230 + (180 - lh) / 2, sel ? DOT_INK : DOT_TEXT, DOT_CENTER, 0);
  }
  dot_text(D, DOT_BODY_S, "Up and down change the digit, left and right move.", 70, 470, DOT_LABEL, DOT_LEFT, IN);
  const char *h[4] = { "A OK", "<> Move", "B Cancel", NULL };
  dock_from(h);
}

static void keys_page(const Page *p) {
  dot_header(D, p->title, p->status);
  // 30 px inside the card: the field, then 4 rows of keys, 80 high at a 92 pitch (Brick), less where the screen is
  // shorter; each row fills the width inside the card: single keys are a tenth of it (81 px on the Brick), and the
  // named keys (DEL, SPACE, OK) share what's left of their row
  int kh = (DOT_CONTENT_BOTTOM - 30 - 228 - 3 * 12) / 4; if (kh > 80) kh = 80;
  int kp = kh + 12, unit = (IN - 9 * 8) / 10, wide = unit;
  dot_card(D, 40, 96, CW, 228 + 3 * kp + kh + 30 - 96);
  dot_rect(D, 70, 126, IN, 72, 26, DOT_RAISED, 255);   // the text typed so far
  char shown[80]; snprintf(shown, sizeof shown, "%s_", p->input);
  dot_text(D, DOT_VALUE_L, shown, 100, 162 - dot_line_h(D, DOT_VALUE_L) / 2, DOT_TEXT, DOT_LEFT, IN - 54);
  int k = 0, row = 0, col = 0, row_start = 1;
  for (const char *q = p->keys; *q; ) {
    if (*q == '|') { row++; col = 0; q++; row_start = 1; continue; }
    if (row_start) {   // count the row's single and named keys: the named ones share what the single ones leave
      int ns = 0, nw = 0;
      for (const char *r = q; *r && *r != '|'; r++) if (*r == '<') { nw++; while (*r && *r != '>') r++; } else ns++;
      if (nw) wide = (10 * unit + 9 * 8 - (ns + nw - 1) * 8 - ns * unit) / nw;   // rows end with the full ones
      row_start = 0;
    }
    char key[16]; int n = 0;
    if (*q == '<') { q++; while (*q && *q != '>' && n < 14) key[n++] = *q++; if (*q == '>') q++; }
    else key[n++] = *q++;
    key[n] = 0;
    int kw = n > 1 ? wide : unit, x = 70 + col, y = 228 + row * kp, sel = k == p->cursor;
    dot_rect(D, x, y, kw, kh, 26, sel ? DOT_PAPER : DOT_RAISED, 255);
    int st = n > 1 ? DOT_LABEL_T : DOT_TITLE;
    dot_text(D, st, key, x + kw / 2, y + (kh - dot_line_h(D, st)) / 2, sel ? DOT_INK : DOT_TEXT, DOT_CENTER, 0);
    col += kw + 8; k++;
  }
  const char *h[4] = { "A Type", "Y Delete", "START Search", "B Back" };
  dock_from(h);
}

// The card comes in and goes the Dot way (dot_rise); app.c holds the page for LEAVE_MS while it goes.
static void loading_page(const Page *p) {
  dot_title(D, "TUNER");
  char t[16]; clock_str(t, sizeof t, "%H:%M"); dot_header(D, NULL, t);
  static Uint32 came, seen;   // when the page came up; when it was last drawn (away for a moment: comes in again)
  Uint32 now = SDL_GetTicks();
  if (!seen || now - seen > 250) came = now;
  seen = now;
  int rise = dot_rise(D, (now - came) / (float)DOT_IN_MS, p->leave);
  // 30 px inside the card: the state (dot and label), the message over up to two lines, then the dots
  const char *msg = p->status[0] ? p->status : "Finding channels";
  // The card sits in the middle of the screen (no dock here), at least under the header.
  int lh = dot_line_h(D, DOT_BODY_S), lines = wrap(0, DOT_BODY_S, msg, 70, 176, DOT_LABEL, IN, 2);
  int ch = 80 + lines * lh + 24 + DOT_DOT_R + 30, y0 = ((H - ch) / 2 < 96 ? 96 : (H - ch) / 2) + rise;
  int dy = y0 + 80 + lines * lh + 24;
  dot_card(D, 40, y0, CW, ch);
  text_wrap(DOT_BODY_S, msg, 70, y0 + 80, DOT_LABEL, IN, 2);
  dot_adot(D, 70, y0 + 30 + (dot_line_h(D, DOT_LABEL_T) - 14) / 2, dot_accent(D));
  dot_text(D, DOT_LABEL_T, p->title, 98, y0 + 30, DOT_TEXT, DOT_LEFT, 0);
  int nd = (IN - 2 * DOT_DOT_R) / 18 + 1;   // dots across the card (49 on the Brick), filling up while it works
  int lit = still ? 6 : (int)(SDL_GetTicks() / 120 % (nd + 1));
  for (int i = 0; i < nd; i++) dot_circle(D, 70 + DOT_DOT_R + i * 18, dy, DOT_DOT_R, i < lit ? DOT_TEXT : DOT_TRACK);
  dot_set_alpha(D, 1);
}

static void dot_page(const Page *p) {
  dot_set_accent(D, ACCENT);
  ground(p->tv_on);
  if (p->kind == PAGE_LOADING) { loading_page(p); dot_set_night(D, 0); return; }
  if (p->kind == PAGE_PIN) { pin_page(p); dot_set_night(D, 0); return; }
  if (p->kind == PAGE_KEYS) { keys_page(p); dot_set_night(D, 0); return; }
  int front = p->page_no == 100, pill_rows = ROWS;
  // the title, and the count or help at the right; help that doesn't fit there goes in a pill below
  const char *right = p->kind == PAGE_LIST || p->kind == PAGE_GUIDE ? p->status : p->help;
  int fits = dot_text_w(D, DOT_LABEL_T, p->title) + dot_text_w(D, DOT_LABEL_T, right) + 60 <= CW;
  int pill = !front && !fits && right == p->help && p->nrows && p->help[0];   // under the rows, in the fifth row's place at most
  if (pill) pill_rows = p->nrows < ROWS - 1 ? p->nrows : ROWS - 1;
  if (!p->nrows && !(p->kind == PAGE_GUIDE && p->nchs)) message_card("Nothing here", p->help);
  else if (p->kind == PAGE_LIST) list_rows(p);
  else if (p->kind == PAGE_GUIDE) guide_rows(p);
  else menu_rows(p, pill_rows);
  // the header after the list: over the row before, peeking out under it
  if (front) {   // the front page: the name in dots, the clock and the counts
    char t[16], c[140]; clock_str(t, sizeof t, "%H:%M");
    dot_title(D, "TUNER");
    snprintf(c, sizeof c, "%s · %s", p->help, t);
    dot_header(D, NULL, c);
  } else dot_header(D, p->title, fits ? right : NULL);
  if (pill) {
    char l[200]; fit(l, sizeof l, DOT_UI, p->help, CW - 48);
    dot_pill(D, 40, 96 + pill_rows * PITCH + (DOT_ROW_H - DOT_PILL_H) / 2, l, 0, 0, DOT_LEFT);
  }
  dock_from(p->hints);
  dot_set_night(D, 0);
}

// Over the picture: the channel in a pill top left, its number and the time top right, and a card at the bottom
// with what's on now (how far it has got) and what's next.
static int behind_s(const Channel *c);
static int banner_h(const Channel *c) {
  const Programme *cur, *next; now_next(c, time(NULL) - behind_s(c), &cur, &next);
  int lab = dot_line_h(D, DOT_LABEL_T), tit = dot_line_h(D, DOT_TITLE), bod = dot_line_h(D, DOT_BODY_S);
  return cur ? 34 + lab + 12 + tit + 16 + 24 + 16 + bod + 40 : 34 + tit + 10 + bod + 40;
}
// Top right: the channel's number and the time (its name is in the band).
// How far behind live the channel shown plays (paused, then played on), in seconds; 0 when live.
static int behind_s(const Channel *c) { return c && c == tv_channel() ? (int)(tv_behind_ms() / 1000) : 0; }
static void banner_pills(const Channel *c, int number) {
  char t[16], b[64]; clock_str(t, sizeof t, "%H:%M");
  int bs = behind_s(c);
  if (bs) snprintf(b, sizeof b, "CH %d · %s · %d:%02d BEHIND", number, t, bs / 60, bs % 60);
  else snprintf(b, sizeof b, "CH %d · %s", number, t);
  dot_pill(D, RIGHT, 36, b, 0, 1, DOT_RIGHT);
}
// Inside the band (top y), 30 px inside the content's margin: Now and the times, the title, the progress, what's next.
static void banner_info(const Channel *c, int y) {
  time_t now = time(NULL) - behind_s(c);   // what's on in the part being watched
  const Programme *cur, *next; now_next(c, now, &cur, &next);
  int lab = dot_line_h(D, DOT_LABEL_T), tit = dot_line_h(D, DOT_TITLE);
  if (!cur) {
    dot_text(D, DOT_TITLE, c->name, 70, y + 34, DOT_TEXT, DOT_LEFT, IN);
    dot_text(D, DOT_BODY_S, "No guide for this channel", 70, y + 34 + tit + 10, DOT_LABEL, DOT_LEFT, IN);
    return;
  }
  char t1[8], t2[8], l[220];
  hhmm(t1, sizeof t1, cur->start); hhmm(t2, sizeof t2, cur->stop);
  int ly = y + 34;
  dot_adot(D, 70, ly + (lab - 14) / 2, dot_accent(D));
  // the channel, then Now and the times (the name shortened if they don't fit, the times never)
  char tm[32]; snprintf(tm, sizeof tm, " · Now · %s–%s", t1, t2);
  int room = RIGHT - 30 - 26 - 16 - 98 - dot_text_w(D, DOT_LABEL_T, tm);
  fit(l, sizeof l, DOT_LABEL_T, c->name, room);
  strncat(l, tm, sizeof l - strlen(l) - 1);
  dot_text(D, DOT_LABEL_T, l, 98, ly, DOT_TEXT, DOT_LEFT, 0);
  if (is_fav(c->key)) dot_icon(D, DOT_I_STAR, RIGHT - 30 - 13, ly + lab / 2, 26, DOT_TEXT);
  int ty = ly + lab + 12;
  dot_text(D, DOT_TITLE, cur->title, 70, ty, DOT_TEXT, DOT_LEFT, IN);
  long len = (long)(cur->stop - cur->start); if (len < 1) len = 1;
  int py = ty + tit + 16;
  dot_progress(D, 70, py, IN, (float)(now - cur->start) / len, 0);
  if (next) { hhmm(t1, sizeof t1, next->start); snprintf(l, sizeof l, "Next %s · %s", t1, next->title); }
  else l[0] = 0;
  dot_text(D, DOT_BODY_S, l, 70, py + 24 + 16, DOT_LABEL, DOT_LEFT, IN);
}
static void dot_banner(const Channel *c, int number, int up) {
  static DotSlide sl; static DotSwap sw; static const Channel *was; static int was_n, now_n; static float hb;
  float e = dot_slide(D, &sl, up);
  if (e <= 0) { was = c; was_n = now_n = number; hb = 0; dot_swap(D, &sw, c, 0, &e); band_top = H; return; }
  if (c != was) { if (now_n != number) was_n = now_n; was = c; }   // the number that goes with the old one
  now_n = number;
  float fa; const Channel *show = dot_swap(D, &sw, c, 1, &fa);
  int show_n = show == c ? number : was_n;
  dot_set_accent(D, ACCENT);
  int th = banner_h(show);
  hb = hb <= 0 || still ? th : hb + (th - hb) * 0.25f;   // the band eases to the height of what's in it
  int h = (int)lroundf(hb), y = H - h + (int)lroundf((1 - e) * h);
  dot_set_alpha(D, e * fa); banner_pills(show, show_n);   // the pills fade
  dot_set_alpha(D, 1); dot_band(D, y, h);                  // the band slides
  band_top = y;
  dot_set_alpha(D, fa); banner_info(show, y);
  dot_set_alpha(D, 1);
}

static void dot_toast_(const char *m, int line) {
  if (line == 0) { dot_toast(D, m, 1); return; }
  dot_pill(D, W / 2, 120, m, 1, 0, DOT_CENTER);   // a second line: LOADING while a plain tuning screen waits
}

// The volume, when it changes: a pill at the top with a row of dots.
static void dot_volume(int v, int max, int muted) {
  int dots = 20, on = muted ? 0 : v * dots / (max > 0 ? max : 1);
  const char *label = muted ? "Muted" : "Volume";
  int lw = dot_text_w(D, DOT_UI, label), w = 48 + lw + 24 + dots * DOT_DOT_PITCH, x = (W - w) / 2;
  dot_rect(D, x, 36, w, DOT_PILL_H, DOT_PILL_H / 2, DOT_CARD, 219);
  dot_text(D, DOT_UI, label, x + 24, 36 + (DOT_PILL_H - dot_line_h(D, DOT_UI)) / 2, DOT_TEXT, DOT_LEFT, 0);
  for (int i = 0; i < dots; i++) dot_circle(D, x + 24 + lw + 24 + i * DOT_DOT_PITCH + DOT_DOT_R, 36 + DOT_PILL_H / 2, DOT_DOT_R, i < on ? DOT_TEXT : DOT_TRACK);
}

// The test card, shown on long waits: black, the time in dots, the name under it.
void draw_testcard(void) {
  SDL_SetRenderDrawColor(ren, 0, 0, 0, 255); SDL_RenderClear(ren);
  char t[16]; clock_str(t, sizeof t, "%H:%M");
  int lh = dot_line_h(D, DOT_DISPLAY_XL), tw = dot_text_w(D, DOT_DISPLAY_XL, t);
  dot_time(D, DOT_DISPLAY_XL, t, (W - tw) / 2, H / 2 - lh, DOT_TEXT, DOT_LEFT);
  dot_text(D, DOT_LABEL_T, "Tuner", W / 2, H / 2 + 20, DOT_LABEL, DOT_CENTER, 0);
}

void ui_searching(void) {
  if (still || (SDL_GetTicks() / 600) % 2) dot_pill(D, W / 2, H - 120, "Searching for signal", 1, 0, DOT_CENTER);
}

void ui_no_signal(const char *name, const char *reason) {
  dot_set_accent(D, ACCENT);
  dot_ground(D);
  dot_header(D, "No signal", NULL);
  int dm = dot_line_h(D, DOT_DISPLAY_M), tit = dot_line_h(D, DOT_TITLE), bod = dot_line_h(D, DOT_BODY_S);
  int ty = 96 + 30 + dm + 18, ry = ty + tit + 8, lines = wrap(0, DOT_BODY_S, reason, 70, ry, DOT_LABEL, IN, 2);
  dot_card(D, 40, 96, CW, ry + lines * bod + 26 - 96);
  dot_text(D, DOT_DISPLAY_M, "NO SIGNAL", 70, 126, DOT_TEXT, DOT_LEFT, IN);
  dot_text(D, DOT_TITLE, name, 70, ty, DOT_TEXT, DOT_LEFT, IN);
  text_wrap(DOT_BODY_S, reason, 70, ry, DOT_LABEL, IN, 2);
  DotHint h[2] = { { "UP DOWN", "Another channel" }, { "B", "Back" } };
  dot_dock(D, h, 2);
}

void ui_notice(const char *msg) { dot_frame(D); dot_pill(D, W / 2, 36, msg, 1, 0, DOT_CENTER); }

// Stats for nerds (SELECT while watching): "LABEL|value" lines in a card.
// The audio track picked: a Dot notice in the middle ("AUDIO 2/3: English" -> AUDIO 2 OF 3 over English).
int ui_audio(const char *label, Uint32 since) {
  int cur = 0, n = 0; char head[32] = "AUDIO", name[64];
  const char *colon = strstr(label, ": ");
  if (colon && sscanf(label, "AUDIO %d/%d", &cur, &n) == 2) { snprintf(head, sizeof head, "AUDIO %d OF %d", cur, n); snprintf(name, sizeof name, "%s", colon + 2); }
  else snprintf(name, sizeof name, "%s", !strcmp(label, "ONE AUDIO TRACK") ? "Only one audio track" : !strcmp(label, "NO AUDIO") ? "No audio" : label);
  return dot_notice(D, DOT_I_NOTE, head, name, cur, n, since);
}

void ui_nerd(char lines[][96], int n) { dot_stats(D, lines, n); }
void ui_picker(int show, const char *const *tabs, int ntabs, int tab, const char *const *items, int n, int cursor, int in_use) {
  static DotPicker p;
  dot_set_accent(D, ACCENT);
  dot_picker(D, &p, show, tabs, ntabs, tab, items, n, cursor, in_use);
}
void ui_subtitle(const char *text) { dot_subtitle(D, text, (band_top < H ? band_top : H) - 24); }
// Tuning in, buffering, reconnecting, no Wi-Fi: a Dot busy card in the middle (drawn every frame; show: fades).
void ui_busy(int show, const char *label, const char *value, int spin) {
  static DotSlide s; static char l[48], v[110];
  if (show) { snprintf(l, sizeof l, "%s", label); snprintf(v, sizeof v, "%s", value); }   // what fades out is what was up
  dot_busy(D, &s, show, DOT_I_TV, l, v, spin);
}

static Theme T_DOT = { "Dot", 5, 1, dot_page, dot_banner, dot_toast_, dot_volume };   // list_rows: ROWS, set by themes_init
const Theme *THEMES[] = { &T_DOT };
const int NTHEMES = 1;
