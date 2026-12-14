#include "demo_backend.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <stdint.h>

void herald1to7_freedocs(Document *docs, int count) //#
{
    for (int i = 0; i < count; i++)
        free(docs[i].content);
    free(docs);
}

Document *herald1to7(const char *list, int *count) //#
{
    FILE *input = fopen(list, "r");
    if (!input) return NULL;

    Document *docs = NULL;
    char path[DSIR_MAX_FILENAME + 2];
    int used = 0;
    int failed = 0;
    /* 每行是相对于程序当前工作目录的文章路径。 */
    while (fgets(path, sizeof path, input)) {
        size_t length = strcspn(path, "\r\n");
        if (length >= DSIR_MAX_FILENAME) {
            if (!strchr(path, '\n')) {
                int ch;
                while ((ch = fgetc(input)) != '\n' && ch != EOF) {}
            }
            puts("Skipping an overlong document path.");
            continue;
        }
        path[length] = '\0';
        if (!length) continue;

        FILE *article = fopen(path, "r");
        if (!article) {
            printf("Cannot open document: %s\n", path);
            continue;
        }
        fclose(article);
        // 文档编号和数组大小都要能存得下
        if (used == INT_MAX || (size_t)used >= SIZE_MAX / sizeof(Document)) {
            failed = 1;
            break;
        }
        Document *next = realloc(docs, ((size_t)used + 1) * sizeof(Document));
        if (!next) {
            failed = 1;
            break;
        }
        docs = next;
        docs[used].content = NULL;
        docs[used].content_len = 0;
        docs[used].total_terms = 0;
        docs[used].unique_terms = 0;
        docs[used].id = used + 1;
        strcpy(docs[used].filepath, path);
        // 最后一个路径分隔符之后就是文件名
        int start = 0;
        for (int i = 0; path[i] != '\0'; i++) {
            if (path[i] == '/' || path[i] == '\\') start = i + 1;
        }
        strcpy(docs[used].filename, path + start);
        used++;
    }
    if (ferror(input)) failed = 1;
    fclose(input);
    if (failed) {
        herald1to7_freedocs(docs, used); //#
        return NULL;
    }
    *count = used;
    return docs;
}

void herald3to7_free(IndexEntry *head) //#
{
    while (head) {
        IndexEntry *next = head->next;
        Posting *posting = head->postings;
        while (posting) {
            Posting *following = posting->next;
            free(posting);
            posting = following;
        }
        free(head);
        head = next;
    }
}

const IndexEntry *herald3to4and5(const IndexEntry *head, const char *term) //#
{
    while (head && strcmp(head->term, term) != 0)
        head = head->next;
    return head;
}

int herald3to6_terms(const IndexEntry *head) //#
{
    int count = 0;
    for (; head; head = head->next) count++;
    return count;
}

int herald3to6_postings(const IndexEntry *head) //#
{
    int count = 0;
    for (; head; head = head->next)
        for (const Posting *p = head->postings; p; p = p->next) count++;
    return count;
}

static int letter(int ch)
{
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
}

static char lower_letter(int ch)
{
    return (char)((ch >= 'A' && ch <= 'Z') ? ch + ('a' - 'A') : ch);
}

/* 对当前文章的重复词，直接增加其链表表头的词频。 */
static int add_term(IndexEntry **head, const char *word, Document *doc)
{
    IndexEntry *entry = *head;
    while (entry && strcmp(entry->term, word) != 0) entry = entry->next;
    if (!entry) {
        entry = malloc(sizeof(IndexEntry));
        if (!entry) return 0;
        strcpy(entry->term, word);
        entry->postings = NULL;
        entry->next = *head;
        *head = entry;
    }
    if (!entry->postings || entry->postings->doc_id != doc->id) {
        Posting *posting = malloc(sizeof(Posting));
        if (!posting) return 0;
        posting->doc_id = doc->id;
        posting->freq = 0;
        posting->next = entry->postings;
        entry->postings = posting;
        doc->unique_terms++;
    }
    entry->postings->freq++;
    doc->total_terms++;
    return 1;
}

static int index_document(FILE *article, IndexEntry **head, Document *doc)
{
    char word[DSIR_MAX_TERM];
    size_t length = 0;
    int ch;
    /* 长词保留前 DSIR_MAX_TERM - 1 个字符，与查询规则一致。 */
    do {
        ch = fgetc(article);
        if (letter(ch)) {
            if (length < sizeof word - 1) word[length++] = lower_letter(ch);
        } else if (length) {
            word[length] = '\0';
            if (!add_term(head, word, doc)) return 0;
            length = 0;
        }
    } while (ch != EOF);
    if (ferror(article)) return 0;
    return 1;
}

int herald3to7_build(Document *docs, int count, IndexEntry **head) //#
{
    // 每篇只暂存两个统计数字，全部读完再更新原数组
    typedef struct {
        int total;
        int unique;
    } Counts;
    Counts *stats = calloc(count, sizeof(Counts));
    if (!stats) return 0;

    IndexEntry *new_head = NULL;
    int i;
    for (i = 0; i < count; i++) {
        FILE *article = fopen(docs[i].filepath, "r");
        if (!article) {
            printf("Cannot reopen document: %s\n", docs[i].filepath);
            break;
        }
        Document current = docs[i];
        current.total_terms = 0;
        current.unique_terms = 0;
        int ok = index_document(article, &new_head, &current);
        fclose(article);
        if (!ok) break;
        stats[i].total = current.total_terms;
        stats[i].unique = current.unique_terms;
    }
    if (i < count) {
        herald3to7_free(new_head); //#
        free(stats);
        return 0;
    }
    for (i = 0; i < count; i++) {
        docs[i].total_terms = stats[i].total;
        docs[i].unique_terms = stats[i].unique;
    }
    free(stats);
    *head = new_head;
    return 1;
}

int herald4to7(const IndexEntry *head, int count, const char *query, //#
                Result *results, int limit)
{
    char words[DSIR_MAX_QUERY / 2 + 1][DSIR_MAX_TERM];
    int used = 0;
    while (*query) {
        if (!letter(*query)) {
            query++;
            continue;
        }
        char word[DSIR_MAX_TERM];
        size_t length = 0;
        while (letter(*query)) {
            if (length < sizeof word - 1) word[length++] = lower_letter(*query);
            query++;
        }
        word[length] = '\0';
        int i = 0;
        while (i < used && strcmp(words[i], word) != 0) i++;
        if (i == used) strcpy(words[used++], word);
    }
    if (!used) return -1;

    double *scores = calloc((size_t)count, sizeof(double));
    int *matched = calloc((size_t)count, sizeof(int));
    if (!scores || !matched) {
        free(scores);
        free(matched);
        return -2;
    }
    for (int i = 0; i < used; i++) {
        const IndexEntry *entry = herald3to4and5(head, words[i]); //#
        if (entry == NULL) continue;
        for (const Posting *p = entry->postings; p; p = p->next) {
            scores[p->doc_id - 1] += p->freq;
            matched[p->doc_id - 1]++;
        }
    }
    int total = 0;
    for (int i = 0; i < count; i++)
        if (matched[i]) total++;

    /* 每轮选出最高分，同分时先选编号较小的文档。 */
    for (int row = 0; row < total && row < limit; row++) {
        int best = -1;
        for (int i = 0; i < count; i++)
            if (scores[i] > 0 && (best < 0 || scores[i] > scores[best])) best = i;
        strcpy(results[row].filename, "");
        results[row].doc_id = best + 1;
        results[row].score = scores[best];
        results[row].matched_terms = matched[best];
        scores[best] = 0;
    }
    free(scores);
    free(matched);
    return total;
}
