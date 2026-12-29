/* The next episode's source (next_release): the one picked by hand for the series, whatever stood in for it, else the
   episode before's. The names are those the addons gave for two episodes and the season after. */
#include "core/best.h"
#include "core/stremio.h"
#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

static struct {
  char id[64], vid[80];
  Stream previousEpisode, seriesPick;
} P;
static Stream pick, own; /* what the store holds: the series' picked source, and the one this episode last played */
int sb_resume_stream(const char *id, const char *vid, Stream *out) {
  assert(!strcmp(id, P.id));
  const Stream *s = !strcmp(vid, "*") ? &pick : &own;
  if (s->url[0])
    *out = *s;
  return s->url[0] != 0;
}
/* the rest of the app, as far as best.c asks it */
const char *T(const char *en) {
  return en;
}
const char *T1(const char *en, const char *k, const char *v) {
  (void)k;
  (void)v;
  return en;
}
const TvCaps *best_caps(void) {
  return NULL;
}
double best_net_mbps(void) {
  return 0;
}
#include "nextsource.inc"

#define S7 "1111111111111111111111111111111111111111"
#define S8 "2222222222222222222222222222222222222222"
#define ALL "3333333333333333333333333333333333333333"
static Stream torrentio(const char *hash, const char *pack, const char *file) {
  Stream s;
  memset(&s, 0, sizeof s);
  s.addonKey = 1;
  snprintf(s.addon, sizeof s.addon, "Torrentio TB");
  snprintf(s.name, sizeof s.name, "[TB+] Torrentio\n1080p");
  snprintf(s.title, sizeof s.title, "%s\n%s\nDubbed / Dual Audio", pack, file);
  snprintf(s.filename, sizeof s.filename, "%s", file);
  snprintf(s.binge, sizeof s.binge, "torrentio|%s", hash);
  snprintf(s.url, sizeof s.url, "https://addon.example/resolve/debrid/key/%s/null/1/%s", hash, file);
  return s;
}
static Stream aio(const char *langs, const char *file, const char *group) {
  Stream s;
  memset(&s, 0, sizeof s);
  s.addonKey = 2;
  snprintf(s.addon, sizeof s.addon, "AIOStreams");
  snprintf(s.name, sizeof s.name, "[TB] Comet 1080p");
  snprintf(s.title, sizeof s.title, "WEB-DL AVC\n%s\n%s", langs, file);
  snprintf(s.filename, sizeof s.filename, "%s", file);
  snprintf(s.binge, sizeof s.binge, "%s", group);
  snprintf(s.url, sizeof s.url, "https://aio.example/%s", file);
  return s;
}
#define PACK7 "Fairy Tail Season 7 (266-277) (Bluray Remux Dual Audio TrueHD 5.1)"
#define PACK8 "Fairy Tail Season 8 (278-328) (Bluray Remux Dual Audio TrueHD 5.1)"
#define WEB "aio|1080p|WEB-DL|Kitsune"

/* the episode `vid` is looked for, `before` (or none) having played before it */
static void episode(const char *vid, const Stream *before) {
  memset(&P, 0, sizeof P);
  snprintf(P.id, sizeof P.id, "tt1");
  snprintf(P.vid, sizeof P.vid, "%s", vid);
  memset(&own, 0, sizeof own);
  assert(series_source(before) == (before || (pick.url[0] && strcmp(vid, P.id)))); /* a film has no such source */
}

int main(void) {
  Stream e711 = torrentio(S7, PACK7, "Fairy Tail - S07E11 - Challenger Bluray-1080p Remux.mkv");
  Stream e712 = torrentio(S7, PACK7, "Fairy Tail - S07E12 - Message of Flame Bluray-1080p Remux.mkv");
  Stream e801 = torrentio(S8, PACK8, "Fairy Tail - S08E01 - The Lamia Scale Bluray-1080p Remux.mkv");
  Stream e802 = torrentio(S8, PACK8, "Fairy Tail - S08E02 - Conclusion Bluray-1080p Remux.mkv");
  Stream other8 = torrentio(ALL, PACK8, "Fairy Tail - S08E02 - Conclusion Bluray-1080p Remux v2.mkv");
  Stream small8 = torrentio(ALL, "[Judas] Fairy Tail (Seasons 1-8) [BD 1080p][HEVC x265 10bit][Dual-Audio]",
                            "[Judas] Fairy Tail (2014) - 278.mkv");
  Stream web712 = aio("English | Japanese", "Fairy.Tail.S07E12.1080p.WEB-DL-Kitsune.mkv", WEB);
  Stream web801 = aio("English | Japanese", "Fairy.Tail.S08E01.One.1080p.WEB-DL-Kitsune.mkv", WEB);
  Stream web802 = aio("English | Japanese", "Fairy.Tail.S08E02.Two.1080p.WEB-DL-Kitsune.mkv", WEB);
  Stream ita802 = aio("Italian", "Fairy.Tail.S08E02.Due.1080p.WEB-DL-Kitsune.mkv", WEB);

  /* nothing picked by hand: the same pack surely, though its link does not say which torrent it is */
  episode("tt1:7:12", &e711);
  assert(next_release(&e712) == 2);
  assert(next_release(&web712) == 0);
  assert(next_release(&e711) == 0); /* the episode before again */
  /* and in another torrent the usual choice, as another addon's group is only likely */
  episode("tt1:8:1", &e712);
  assert(next_release(&e801) == 0 && next_release(&web801) == 0);
  episode("tt1:8:2", &web801);
  assert(next_release(&web802) == 1 && next_release(&ita802) == 1);

  /* picked by hand: its pack, then the new season's pack of the same kind, not a smaller file of the same addon */
  pick = e711;
  episode("tt1:7:12", &e711);
  assert(next_release(&e712) == 6 && next_release(&web712) == 0 && next_release(&e711) == 0);
  episode("tt1:8:1", &e712);
  assert(next_release(&e801) == 2 && next_release(&small8) == 0 && next_release(&web801) == 0);
  /* of two such packs the one the episode before played */
  episode("tt1:8:2", &e801);
  assert(next_release(&e802) == 3 && next_release(&other8) == 2);
  /* another addon stood in for it: back to the picked kind, else on with the one that stood in */
  episode("tt1:8:2", &web801);
  assert(next_release(&e802) == 2 && next_release(&web802) == 1);
  /* from the title's page nothing played before */
  episode("tt1:8:1", NULL);
  assert(next_release(&e801) == 2 && next_release(&web801) == 0);
  /* back to the episode it was picked for: that very file; another one's answer with it is not this episode */
  episode("tt1:7:11", &e712);
  own = e711;
  assert(next_release(&e711) == 7 && next_release(&e712) == 0);
  episode("tt1:7:12", NULL);
  assert(next_release(&e711) == 0);

  /* a group of the same name in another dub is only likely, also for a picked source */
  pick = web801;
  episode("tt1:8:2", &web801);
  assert(next_release(&web802) == 4 && next_release(&ita802) == 1);

  episode("tt1", NULL);
  return 0;
}
