#ifndef SB_SUBPICK_H
#define SB_SUBPICK_H
#include "core/video.h"
#include "core/subs.h"
#include <ctype.h>
#include <string.h>
#include <strings.h>

/* The MKV index is the ordinal among all subtitle tracks, including bitmap tracks.
   Reject a contradictory language or a non-text codec even when the ordinal matches. */
static inline int native_text_match(const VidTrack *file, const VidTrack *backend) {
  const char *c = backend->codec;
  if (file->idx != backend->idx || (*c && strcasecmp(c, "srt") && strcasecmp(c, "subrip") &&
                                    strcasecmp(c, "webvtt") && strcasecmp(c, "text")))
    return 0;
  return !*file->lang || !*backend->lang || !strcasecmp(file->lang, "und") ||
         !strcasecmp(backend->lang, "und") || subs_lang_match(file->lang, backend->lang);
}

/* a word on its own in a track's name, in either case; "non-forced" and "not forced" do not say it */
static inline int name_says(const char *name, const char *word) {
  size_t l = strlen(word);
  for (const char *p = name; *p; p++) {
    if (strncasecmp(p, word, l) || isalnum((unsigned char)p[l]) || (p > name && isalnum((unsigned char)p[-1])))
      continue;
    if (p - name >= 4 && (!strncasecmp(p - 4, "non", 3) || !strncasecmp(p - 4, "not", 3)))
      continue;
    return 1;
  }
  return 0;
}
/* Some files do not flag their forced tracks and only name them so: "English Forced", or "FRC" beside the whole track.
   "FRC" counts only with another track in the same language, as it can stand for French (Canada) too */
static inline void mark_forced_by_name(VidTrack *tracks, int n) {
  for (int i = 0; i < n; i++) {
    int frc = name_says(tracks[i].name, "frc"), whole = 0;
    for (int k = 0; frc && !whole && k < n; k++)
      whole = !tracks[k].forced && !strcasecmp(tracks[k].lang, tracks[i].lang) && !name_says(tracks[k].name, "frc") &&
              !name_says(tracks[k].name, "forced");
    if (whole || name_says(tracks[i].name, "forced"))
      tracks[i].forced = 1;
  }
}

static inline const VidTrack *find_embedded_sub(const VidTrack *tracks, int n, const char *want) {
  const VidTrack *best = NULL;
  for (int i = 0; i < n; i++) {
    const VidTrack *track = &tracks[i];
    const char *lang = track->lang;
    if (!*lang || (!strncasecmp(lang, "und", 3) && (!lang[3] || lang[3] == '-' || lang[3] == '_')))
      lang = track->name;
    if (subs_lang_match(lang, want) && (!best || (best->forced && !track->forced)))
      best = track;
  }
  return best;
}

static inline const VidTrack *file_first_track(const VidTrack *tracks, int n, const char *want) {
  const VidTrack *exact = find_embedded_sub(tracks, n, want);
  const char *fallback = subs_lang_fallback(want);
  return exact || !fallback ? exact : find_embedded_sub(tracks, n, fallback);
}
/* Settings > Subtitles > "Forced subtitles": with no other subtitle chosen, the file's forced track in the language of
   the sound (the lines it translates: signs, a scene in another language), as Stremio does. None for a sound with no
   language */
static inline const VidTrack *find_forced_sub(const VidTrack *tracks, int n, const char *audio) {
  if (!audio || !*audio || !strncasecmp(audio, "und", 3))
    return NULL;
  const char *fallback = subs_lang_fallback(audio);
  for (int i = 0; i < n; i++) {
    const char *lang = tracks[i].lang;
    if (!*lang || (!strncasecmp(lang, "und", 3) && (!lang[3] || lang[3] == '-' || lang[3] == '_')))
      lang = tracks[i].name;
    if (tracks[i].forced && (subs_lang_match(lang, audio) || (fallback && subs_lang_match(lang, fallback))))
      return &tracks[i];
  }
  return NULL;
}
#endif
