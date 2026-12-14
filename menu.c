/* menu.c -- 功能7：菜单界面（功能8：错误处理贯穿各处理函数）
 * 编排调用：加载(1)、分词(2)、索引(3)、查询(4)、排序(5)、报表(6)、持久化(9)。
 */
#include "dsir_common.h"
#include "persistence.h"
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Document *docs;
static int count;
static IndexEntry *index_head;
static int indexed;

enum InputStatus { INPUT_END, INPUT_OK, INPUT_TOO_LONG };

/* 读完整行。缓冲区装不下时丢弃该行余下字符。 */
static enum InputStatus lh_read_line(char *line, int size)
{
    if (!fgets(line, size, stdin)) return INPUT_END;
    char *newline = strchr(line, '\n');
    if (newline) {
        *newline = '\0';
        return INPUT_OK;
    }
    int ch = getchar();
    if (ch == '\n' || ch == EOF) return INPUT_OK;
    while ((ch = getchar()) != '\n' && ch != EOF) {}
    return INPUT_TOO_LONG;
}

static int lh_parse_number(const char *text, int min, int max, int *number)
{
    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (end == text || errno == ERANGE || value < min || value > max) return 0;
    while (isspace((unsigned char)*end)) end++;
    if (*end) return 0;
    *number = (int)value;
    return 1;
}

static void lh_print_menu(void)
{
    puts("\n1. Load collection");
    puts("2. Build index");
    puts("3. Show statistics");
    puts("4. Search");
    puts("5. View document");
    puts("6. Save report");
    puts("7. Save index");
    puts("8. Load index");
    puts("9. Exit");
    printf("Choice: ");
}

/* 释放当前文档集合与索引，使用与各模块一致的释放函数。 */
static void lh_clear_collection(void)
{
    herald3to7_free(&index_head);          /* 功能3 释放索引 */
    herald1to7_freedocs(docs, count);      /* 功能1 释放文档 */
    index_head = NULL;
    docs = NULL;
    count = 0;
    indexed = 0;
}

static void lh_handle_load(void)
{
    char path[DSIR_MAX_FILENAME];
    printf("Document list [documents.txt]: ");
    enum InputStatus status = lh_read_line(path, sizeof path);
    if (status == INPUT_END) return;
    if (status == INPUT_TOO_LONG) {
        puts("List path is too long.");
        return;
    }

    int new_count = 0;
    Document *new_docs = herald1to7(*path ? path : "documents.txt", &new_count);
    if (!new_docs) {
        puts("Could not load a collection with readable documents.");
        return;
    }
    lh_clear_collection();
    docs = new_docs;
    count = new_count;
    printf("Loaded %d documents.\n", new_count);
}

static void lh_handle_build_index(void)
{
    if (!count) {
        puts("Load a collection first.");
        return;
    }
    if (!herald3to7_build(&index_head, docs, (size_t)count)) {
        puts("Could not build the index.");
        return;
    }
    indexed = 1;
    puts("Index built.");
}

static void lh_handle_statistics(void)
{
    if (!count) {
        puts("Load a collection first.");
        return;
    }
    herald6to7_print(docs, count, index_head);
}

static void lh_handle_search(void)
{
    if (!indexed) {
        puts("Build the index first.");
        return;
    }

    char query[DSIR_MAX_QUERY];
    printf("Query: ");
    enum InputStatus status = lh_read_line(query, sizeof query);
    if (status == INPUT_END) return;
    if (status == INPUT_TOO_LONG) {
        puts("Query is too long.");
        return;
    }
    if (!strpbrk(query, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz")) {
        puts("Query contains no searchable words.");
        return;
    }

    char text[32];
    int limit = 5;
    printf("Top results [5], range 1-%d: ", DSIR_MAX_RESULTS);
    status = lh_read_line(text, sizeof text);
    if (status == INPUT_END) return;
    if (status == INPUT_TOO_LONG ||
        (*text && !lh_parse_number(text, 1, DSIR_MAX_RESULTS, &limit))) {
        puts("Invalid result limit.");
        return;
    }

    /* 1. 功能2：把查询串分词成词条（去重），供功能5打分用 */
    char terms[DSIR_MAX_QUERY / 2 + 1][DSIR_MAX_TERM];
    const char *term_ptrs[DSIR_MAX_QUERY / 2 + 1];
    int n_terms = 0;
    const char *pos = query;
    char t[DSIR_MAX_TERM];
    while (herald2to3and4(&pos, t)) {
        int dup = 0;
        for (int i = 0; i < n_terms; i++) {
            if (strcmp(terms[i], t) == 0) { dup = 1; break; }
        }
        if (!dup) {
            strcpy(terms[n_terms], t);
            term_ptrs[n_terms] = terms[n_terms];
            n_terms++;
        }
    }
    if (n_terms == 0) {
        puts("Query contains no searchable words.");
        return;
    }

    /* 2. 功能4：检索候选文档编号 */
    int doc_ids[DSIR_MAX_RESULTS];
    int n_docs = herald4to7(index_head, query, doc_ids, DSIR_MAX_RESULTS);
    if (n_docs == 0) {
        printf("Query: %s\nMatches: 0\nNo matching documents.\n", query);
        return;
    }

    /* 3. 功能5：打分 + 降序排序 */
    Result results[DSIR_MAX_RESULTS];
    int n_results = herald5to4(index_head, term_ptrs, n_terms, doc_ids, n_docs, results);

    /* 4. 展示 top-K（回填文件名） */
    int shown = n_results < limit ? n_results : limit;
    for (int i = 0; i < shown; i++) {
        strcpy(results[i].filename, docs[results[i].doc_id - 1].filename);
    }
    printf("Query: %s\nMatches: %d\n", query, n_results);
    for (int i = 0; i < shown; i++) {
        printf("%d. [ID %d] %s | score %.0f | matched terms %d\n",
               i + 1, results[i].doc_id, results[i].filename,
               results[i].score, results[i].matched_terms);
    }
}

static void lh_handle_view_document(void)
{
    if (!count) {
        puts("Load a collection first.");
        return;
    }

    char text[32];
    int id;
    printf("Document ID (1-%d): ", count);
    enum InputStatus status = lh_read_line(text, sizeof text);
    if (status == INPUT_END) return;
    if (status == INPUT_TOO_LONG || !lh_parse_number(text, 1, count, &id)) {
        puts("Invalid document ID.");
        return;
    }

    const Document *doc = &docs[id - 1];
    FILE *article = fopen(doc->filepath, "r");
    if (!article) {
        printf("Cannot open document: %s\n", doc->filepath);
        return;
    }
    puts(doc->filepath);
    if (indexed)
        printf("Total terms: %d | Unique terms: %d\n", doc->total_terms, doc->unique_terms);
    char line[512];
    int has_text = 0;
    while (fgets(line, sizeof line, article)) {
        has_text = 1;
        fputs(line, stdout);
    }
    if (ferror(article)) puts("\nCould not finish reading the document.");
    else if (!has_text) puts("(Empty document)");
    else putchar('\n');
    fclose(article);
}

static void lh_handle_save_report(void)
{
    if (!count) {
        puts("Load a collection first.");
        return;
    }
    if (herald6to7_save(docs, count, index_head, "report.txt") != 0) {
        puts("Could not write report.txt.");
        return;
    }
    puts("Saved report.txt.");
}

static void lh_handle_save_index(void)
{
    if (!indexed) {
        puts("Build the index first.");
        return;
    }
    long bytes = 0;
    PersistStatus st = herald9to7_save("dsir_index.idx", docs, count, index_head, &bytes);
    if (st == DSIR_PERSIST_OK) {
        printf("Index saved successfully (%ld bytes).\n", bytes);
    } else {
        printf("Save failed: %s\n", herald9to7_strerror(st));
    }
}

static void lh_handle_load_index(void)
{
    Document *new_docs = NULL;
    int new_count = 0;
    IndexEntry *new_index = NULL;
    PersistStatus st = herald9to7_load("dsir_index.idx", &new_docs, &new_count, &new_index);
    if (st != DSIR_PERSIST_OK) {
        printf("Load failed: %s\n", herald9to7_strerror(st));
        return;
    }
    lh_clear_collection();
    docs = new_docs;
    count = new_count;
    index_head = new_index;
    indexed = 1;
    printf("Index reloaded: %d documents.\n", new_count);
}

int main(void)
{
    int running = 1;
    while (running && !feof(stdin) && !ferror(stdin)) {
        char line[64];
        int choice;
        lh_print_menu();
        enum InputStatus status = lh_read_line(line, sizeof line);
        if (status == INPUT_END) break;
        if (status == INPUT_TOO_LONG || !lh_parse_number(line, 1, 9, &choice)) {
            puts("Invalid choice. Enter a number from 1 to 9.");
            continue;
        }
        switch (choice) {
            case 1: lh_handle_load();         break;
            case 2: lh_handle_build_index();  break;
            case 3: lh_handle_statistics();   break;
            case 4: lh_handle_search();       break;
            case 5: lh_handle_view_document();break;
            case 6: lh_handle_save_report();  break;
            case 7: lh_handle_save_index();   break;
            case 8: lh_handle_load_index();   break;
            case 9: running = 0;              break;
        }
    }
    lh_clear_collection();
    return 0;
}
