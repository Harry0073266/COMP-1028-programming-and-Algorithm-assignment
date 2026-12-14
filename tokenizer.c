/* tokenizer.c -- Part 2: split text into words and lowercase them.
 *
 * One pass over the text. Letters build a word, anything else ends it.
 * Words are lowercased, punctuation only separates, empty pieces are dropped,
 * words with fewer than 2 letters are dropped (see the macro), and very long
 * words are cut at 63 bytes.
 *
 * Both counters are filled here, in the same pass:
 *   doc->total_terms   all words, duplicates included
 *   doc->unique_terms  different words only
 *
 * strtok is not used: it writes '\0' over the separators and destroys the
 * original text, so "View Document" would show a broken document.
 */

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "dsir_common.h"

/* Words shorter than this are dropped. Default 2 means single letters like a or I
 * are not kept. Change it to 1 to keep them. */
#ifndef DSIR_MIN_TERM_LEN
#define DSIR_MIN_TERM_LEN 2
#endif

/* Small hash set, used only to count different words.
 *
 * slots point into one arena. The arena is text length + 1 bytes, because all
 * different words together can never need more than their letters plus one end
 * mark each, and they all come from the text.
 */
typedef struct TermSet {
    char  **slots;
    size_t  cap;        /* number of slots, a power of two */
    size_t  used;       /* different words stored */
    char   *arena;
    size_t  arena_size;
    size_t  arena_used;
} TermSet;

/* FNV-1a: mix the characters into a number. */
static size_t hash_term(const char *s)
{
    size_t h = 2166136261u;
    while (*s != '\0') {
        h ^= (size_t)(unsigned char)*s++;
        h *= 16777619u;
    }
    return h;
}

/* 64 slots to start, arena as big as the text. */
static int set_init(TermSet *set, size_t content_len)
{
    set->cap = 64;
    set->used = 0;
    set->arena_used = 0;
    set->arena_size = content_len + 1u;

    set->slots = (char **)calloc(set->cap, sizeof(char *));
    set->arena = (char *)malloc(set->arena_size);
    if (set->slots == NULL || set->arena == NULL) {
        free(set->slots);
        free(set->arena);
        set->slots = NULL;
        set->arena = NULL;
        return 0;               /* no memory, caller stops counting */
    }
    return 1;
}

static void set_free(TermSet *set)
{
    free(set->slots);
    free(set->arena);
    set->slots = NULL;
    set->arena = NULL;
}

/* More than 3/4 full: double the slots and put the words back in. */
static int set_grow(TermSet *set)
{
    size_t new_cap = set->cap * 2u;
    char **ns = (char **)calloc(new_cap, sizeof(char *));
    if (ns == NULL) {
        return 0;
    }
    for (size_t i = 0; i < set->cap; i++) {
        if (set->slots[i] == NULL) {
            continue;
        }
        size_t h = hash_term(set->slots[i]) & (new_cap - 1u);
        while (ns[h] != NULL) {
            h = (h + 1u) & (new_cap - 1u);   /* taken, try the next slot */
        }
        ns[h] = set->slots[i];
    }
    free(set->slots);
    set->slots = ns;
    set->cap = new_cap;
    return 1;
}

/* 1 = new word, 0 = already there, -1 = error. */
static int set_insert(TermSet *set, const char *term)
{
    if ((set->used + 1u) * 4u > set->cap * 3u) {
        if (!set_grow(set)) {
            return -1;
        }
    }

    size_t h = hash_term(term) & (set->cap - 1u);
    while (set->slots[h] != NULL) {
        if (strcmp(set->slots[h], term) == 0) {
            return 0;
        }
        h = (h + 1u) & (set->cap - 1u);
    }

    size_t len = strlen(term);
    if (set->arena_used + len + 1u > set->arena_size) {
        return -1;              /* should not happen, see the comment above */
    }
    char *dst = set->arena + set->arena_used;
    memcpy(dst, term, len + 1u);
    set->arena_used += len + 1u;
    set->slots[h] = dst;
    set->used++;
    return 1;
}

/* Split one document, count as we go, and hand every word to the callback. */
int herald2to3(Document *doc, //#
                      void (*on_term)(const char *term, void *ctx),
                      void *ctx)
{
    if (doc == NULL) {
        return 0;
    }

    doc->total_terms = 0;
    doc->unique_terms = 0;
    if (doc->content == NULL) {
        return 0;               /* empty document */
    }

    TermSet set;
    int initialized = set_init(&set, (size_t)doc->content_len);
    int counting = initialized;

    char buf[DSIR_MAX_TERM];
    size_t len = 0;
    const unsigned char *p = (const unsigned char *)doc->content;

    for (;;) {
        int c = (int)*p;

        if (c != 0 && isalpha(c)) {
            /* Unsigned on purpose: a plain char above 0x80 turns negative and
             * isalpha/tolower would read out of bounds. */
            if (len < (size_t)(DSIR_MAX_TERM - 1)) {
                buf[len++] = (char)tolower(c);
            }
            /* Buffer full: keep walking, the word is cut short at the end. */
        } else {
            if (len >= (size_t)DSIR_MIN_TERM_LEN) {
                buf[len] = '\0';
                doc->total_terms++;

                if (counting) {
                    int fresh = set_insert(&set, buf);
                    if (fresh > 0) {
                        doc->unique_terms++;     /* first time this word shows up */
                    } else if (fresh < 0) {
                        counting = 0;
                    }
                }

                if (on_term != NULL) {
                    on_term(buf, ctx);
                }
            }
            len = 0;
            if (c == 0) {
                break;
            }
        }

        p++;
    }

    if (initialized) {
        set_free(&set);         /* free it even if counting stopped early */
    }

    return doc->total_terms;
}
