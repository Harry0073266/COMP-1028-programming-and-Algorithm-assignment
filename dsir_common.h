/* ============================================================================
 * dsir_common.h —— 全组共享的数据结构与跨模块接口契约
 * Shared types + cross-module interface contract (one header for the whole group)
 * ========================================================================== */

#ifndef DSIR_COMMON_H
#define DSIR_COMMON_H

#include <stddef.h>   /* size_t */

/* ---------------------------- 常量（统一约定） --------------------------- */
#define DSIR_MAX_FILENAME 512    /* 文件名/路径最大长度 */
#define DSIR_MAX_TERM     64     /* 单个词条最大长度   */
#define DSIR_MAX_QUERY    1024   /* 查询串最大长度     */
#define DSIR_MAX_RESULTS  256    /* 单次查询最多返回条数 */

/* ---------------------------- 核心结构体 --------------------------------- */

/* 投递记录：某个词出现在"哪篇文档 + 出现几次"，用单链表串起来。 */
typedef struct Posting {
    int  doc_id;              /* 出现在哪个文档 */
    int  freq;                /* 该词在此文档中的出现次数（词频） */
    struct Posting *next;     /* 指向下一条投递记录 */
} Posting;

/* 倒排索引的一个"词条表项"：term -> 投递链表；词条之间也用链表串联。 */
typedef struct IndexEntry {
    char  term[DSIR_MAX_TERM];/* 规范化后的词条 */
    Posting *postings;        /* 指向该词条的投递链表头 */
    struct IndexEntry *next;  /* 指向下一个词条 */
} IndexEntry;

/* 一篇文档的元信息（加载模块负责填充） */
typedef struct Document {
    int   id;                          /* 文档唯一编号 */
    char  filename[DSIR_MAX_FILENAME]; /* 文件名 */
    char  filepath[DSIR_MAX_FILENAME]; /* 完整路径 */
    int   total_terms;                 /* 总词数（含重复） */
    int   unique_terms;                /* 去重词条数 */
    char *content;                     /* 正文（堆内存，可为 NULL） */
    long  content_len;                 /* 正文字节数 */
} Document;

/* 一条检索结果（排序模块负责填充，界面模块负责展示） */
typedef struct Result {
    int    doc_id;                     /* 文档编号 */
    char   filename[DSIR_MAX_FILENAME];/* 文件名（由界面模块回填） */
    double score;                      /* 相关性得分 */
    int    matched_terms;              /* 命中几个不同的查询词 */
} Result;

/* ---------------------------------------------------------------------------
 * 跨模块接口（herald 命名：herald{生产者}to{消费者1}and{消费者2}...）
 * ------------------------------------------------------------------------- */

/* 功能1 加载（loader.c 实现，菜单调用） */
Document *herald1to7(const char *list, int *count);
void herald1to7_freedocs(Document *docs, int count);

/* 功能2 分词（tokenizer 实现，索引与查询调用）：逐词返回，规范化小写 */
int herald2to3and4(const char **position, char term[DSIR_MAX_TERM]);

/* 功能3 倒排索引（index.c 实现） */
const IndexEntry *herald3to4and5(const IndexEntry *head, const char *term); /* 按词条查索引 */
int herald3to6_terms(const IndexEntry *head);                               /* 唯一词条数 */
int herald3to6_postings(const IndexEntry *head);                            /* 投递关系总数 */
int herald3to7_build(IndexEntry **head, Document documents[], size_t document_count); /* 建索引 */
void herald3to7_free(IndexEntry **head);                                    /* 释放索引 */

/* 功能4 查询（query.c 实现）：检索候选文档编号 */
int herald4to7(const IndexEntry *head, const char *query, int doc_ids[], int capacity);

/* 功能5 排序（ranking.c 实现）：对候选文档打分并降序排序 */
int herald5to4(const IndexEntry *index_head, const char *const terms[], int term_count,
               const int doc_ids[], int doc_count, Result *results);

/* 功能6 报表（reporting.c 实现） */
int herald6to7_print(const Document *docs, int count, const IndexEntry *index_head);
int herald6to7_save(const Document *docs, int count, const IndexEntry *index_head, const char *filepath);

#endif /* DSIR_COMMON_H */
