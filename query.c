// Query.c

#include "dsir_common.h"

/* 在候选数组里查找某个 doc_id，找到返回下标，否则返回 -1 */
static int find_result(int doc_ids[], int count, int doc_id)
{
    int i;
    for (i = 0; i < count; i++) {
        if (doc_ids[i] == doc_id) {
            return i;
        }
    }
    return -1;
}

static int same_word(const char *a, const char *b)
{
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) {
            return 0;
        }
        i++;
    }
    return a[i] == '\0' && b[i] == '\0';
}

// Check whether this query word has already been processed
static int term_was_seen(char seen_terms[][DSIR_MAX_TERM], int seen_count, const char *term)
{
    int i;
    for (i = 0; i < seen_count; i++) {
        if (same_word(seen_terms[i], term)) {
            return 1;
        }
    }
    return 0;
}

/* 功能4：查询处理。对查询串做规范化分词，检索出命中的候选文档编号。
 * 只负责"找出哪些文档相关"，打分与排序交给功能5(ranking)。
 * 返回候选文档个数（0 表示无匹配或参数无效）。 */
int herald4to7(const IndexEntry *head, const char *query, int doc_ids[], int capacity)
{
    char seen_terms[DSIR_MAX_QUERY / 2 + 1][DSIR_MAX_TERM];
    char term[DSIR_MAX_TERM];
    const char *position = query;
    int seen_count = 0;
    int result_count = 0;

    if (query == NULL || doc_ids == NULL || capacity <= 0) {
        return 0;
    }
    if (capacity > DSIR_MAX_RESULTS) {
        capacity = DSIR_MAX_RESULTS;
    }

    while (herald2to3and4(&position, term)) {
        const IndexEntry *entry;
        const Posting *posting;
        int i;

        if (term_was_seen(seen_terms, seen_count, term)) {
            continue;   /* 重复查询词只处理一次 */
        }
        i = 0;
        while (term[i] != '\0') {
            seen_terms[seen_count][i] = term[i];
            i++;
        }
        seen_terms[seen_count][i] = '\0';
        seen_count++;

        entry = herald3to4and5(head, term);
        if (entry == NULL) {
            continue;   /* 该词不在索引里 */
        }

        posting = entry->postings;
        while (posting != NULL) {
            if (find_result(doc_ids, result_count, posting->doc_id) < 0 &&
                result_count < capacity) {
                doc_ids[result_count++] = posting->doc_id;
            }
            posting = posting->next;
        }
    }
    return result_count;
}
