#include "persistence.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define DSIR_INDEX_MAGIC   "DSIR"
#define DSIR_INDEX_VERSION 1U

/* 固定大小文件头 */
typedef struct {
    char     magic[4];
    uint32_t version;
    int32_t  doc_count;
    int32_t  term_count;
    int32_t  total_postings;
    uint32_t reserved;
} IndexFileHeader;

/* 磁盘上的文档元信息记录（不含指针） */
typedef struct {
    int32_t id;
    int32_t total_terms;
    int32_t unique_terms;
    int64_t content_len;
    char    filename[DSIR_MAX_FILENAME];
    char    filepath[DSIR_MAX_FILENAME];
} DiskDocRecord;

/* 磁盘上的单条投递记录 */
typedef struct {
    int32_t doc_id;
    int32_t freq;
} DiskPostingRecord;

/* ----------------------- 内存释放辅助函数 ----------------------- */

void herald9to7_freeindex(IndexEntry *head) { //#
    while (head != NULL) {
        IndexEntry *next_entry = head->next;
        Posting *p = head->postings;
        while (p != NULL) {
            Posting *next_p = p->next;
            free(p);
            p = next_p;
        }
        free(head);
        head = next_entry;
    }
}

void herald9to7_freedocs(Document *docs, int doc_count) { //#
    if (docs == NULL) {
        return;
    }
    for (int i = 0; i < doc_count; ++i) {
        free(docs[i].content);
        docs[i].content = NULL;
    }
    free(docs);
}

const char *herald9to7_strerror(PersistStatus status) { //#
    switch (status) {
        case DSIR_PERSIST_OK:          return "Success";
        case DSIR_PERSIST_ERR_ARG:     return "Invalid argument";
        case DSIR_PERSIST_ERR_IO:      return "File I/O error";
        case DSIR_PERSIST_ERR_FORMAT:  return "Invalid index file format or version";
        case DSIR_PERSIST_ERR_CORRUPT: return "Index file is corrupted or truncated";
        case DSIR_PERSIST_ERR_NOMEM:   return "Out of memory";
        default:                       return "Unknown error";
    }
}

/* ----------------------- 保存索引到二进制文件 ----------------------- */

PersistStatus herald9to7_save(const char *filepath, //#
                                 const Document *docs,
                                 int doc_count,
                                 const IndexEntry *index_head,
                                 long *out_bytes) {
    if (filepath == NULL || filepath[0] == '\0' || doc_count < 0) {
        return DSIR_PERSIST_ERR_ARG;
    }
    if (doc_count > 0 && docs == NULL) {
        return DSIR_PERSIST_ERR_ARG;
    }

    FILE *fp = fopen(filepath, "wb");
    if (fp == NULL) {
        return DSIR_PERSIST_ERR_IO;
    }

    /* 1. 先写入占位文件头，待全部数据写完后用 rewind() 回填精确计数 */
    IndexFileHeader header;
    memset(&header, 0, sizeof(header));
    memcpy(header.magic, DSIR_INDEX_MAGIC, 4);
    header.version   = DSIR_INDEX_VERSION;
    header.doc_count = (int32_t)doc_count;

    if (fwrite(&header, sizeof(header), 1, fp) != 1) {
        fclose(fp);
        return DSIR_PERSIST_ERR_IO;
    }

    /* 2. 写入文档元数据区 */
    for (int i = 0; i < doc_count; ++i) {
        DiskDocRecord rec;
        memset(&rec, 0, sizeof(rec));
        rec.id           = (int32_t)docs[i].id;
        rec.total_terms  = (int32_t)docs[i].total_terms;
        rec.unique_terms = (int32_t)docs[i].unique_terms;
        rec.content_len  = (int64_t)docs[i].content_len;
        strncpy(rec.filename, docs[i].filename, DSIR_MAX_FILENAME - 1);
        strncpy(rec.filepath, docs[i].filepath, DSIR_MAX_FILENAME - 1);

        if (fwrite(&rec, sizeof(rec), 1, fp) != 1) {
            fclose(fp);
            return DSIR_PERSIST_ERR_IO;
        }
    }

    /* 3. 写入倒排索引区，同时统计实际写入的词条数与投递数 */
    int32_t term_count = 0;
    int32_t total_postings = 0;

    for (const IndexEntry *entry = index_head; entry != NULL; entry = entry->next) {
        size_t len = strlen(entry->term);
        if (len >= DSIR_MAX_TERM) {
            len = DSIR_MAX_TERM - 1;
        }
        uint16_t term_len = (uint16_t)len;

        /* 先统计该词条的 posting 数量 */
        int32_t p_count = 0;
        for (const Posting *p = entry->postings; p != NULL; p = p->next) {
            p_count++;
        }

        if (fwrite(&term_len, sizeof(term_len), 1, fp) != 1 ||
            (term_len > 0 && fwrite(entry->term, 1, term_len, fp) != term_len) ||
            fwrite(&p_count, sizeof(p_count), 1, fp) != 1) {
            fclose(fp);
            return DSIR_PERSIST_ERR_IO;
        }

        for (const Posting *p = entry->postings; p != NULL; p = p->next) {
            DiskPostingRecord dpr;
            dpr.doc_id = (int32_t)p->doc_id;
            dpr.freq   = (int32_t)p->freq;
            if (fwrite(&dpr, sizeof(dpr), 1, fp) != 1) {
                fclose(fp);
                return DSIR_PERSIST_ERR_IO;
            }
        }

        term_count++;
        total_postings += p_count;
    }

    /* 4. 记录文件总大小（使用 ftell），再用 rewind 回到文件头更新统计值 */
    long file_size = ftell(fp);
    header.term_count     = term_count;
    header.total_postings = total_postings;

    rewind(fp);
    if (fwrite(&header, sizeof(header), 1, fp) != 1) {
        fclose(fp);
        return DSIR_PERSIST_ERR_IO;
    }

    if (fclose(fp) != 0) {
        return DSIR_PERSIST_ERR_IO;
    }

    if (out_bytes != NULL) {
        *out_bytes = file_size;
    }
    return DSIR_PERSIST_OK;
}

/* ----------------------- 从二进制文件重载索引 ----------------------- */

PersistStatus herald9to7_load(const char *filepath, //#
                                 Document **out_docs,
                                 int *out_doc_count,
                                 IndexEntry **out_index_head) {
    if (filepath == NULL || filepath[0] == '\0' ||
        out_docs == NULL || out_doc_count == NULL || out_index_head == NULL) {
        return DSIR_PERSIST_ERR_ARG;
    }

    *out_docs       = NULL;
    *out_doc_count  = 0;
    *out_index_head = NULL;

    FILE *fp = fopen(filepath, "rb");
    if (fp == NULL) {
        return DSIR_PERSIST_ERR_IO;
    }

    /* 使用 fseek / ftell 检查文件是否至少包含完整文件头 */
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return DSIR_PERSIST_ERR_IO;
    }
    long file_size = ftell(fp);
    if (file_size < (long)sizeof(IndexFileHeader)) {
        fclose(fp);
        return DSIR_PERSIST_ERR_CORRUPT;
    }
    rewind(fp);

    /* 1. 读取并校验文件头 */
    IndexFileHeader header;
    if (fread(&header, sizeof(header), 1, fp) != 1) {
        fclose(fp);
        return DSIR_PERSIST_ERR_IO;
    }

    if (memcmp(header.magic, DSIR_INDEX_MAGIC, 4) != 0 ||
        header.version != DSIR_INDEX_VERSION) {
        fclose(fp);
        return DSIR_PERSIST_ERR_FORMAT;
    }

    if (header.doc_count < 0 || header.term_count < 0 || header.total_postings < 0) {
        fclose(fp);
        return DSIR_PERSIST_ERR_CORRUPT;
    }

    /* 2. 读取文档元数据区 */
    Document *docs = NULL;
    if (header.doc_count > 0) {
        docs = (Document *)calloc((size_t)header.doc_count, sizeof(Document));
        if (docs == NULL) {
            fclose(fp);
            return DSIR_PERSIST_ERR_NOMEM;
        }

        for (int32_t i = 0; i < header.doc_count; ++i) {
            DiskDocRecord rec;
            if (fread(&rec, sizeof(rec), 1, fp) != 1) {
                herald9to7_freedocs(docs, header.doc_count); //#
                fclose(fp);
                return DSIR_PERSIST_ERR_CORRUPT;
            }
            docs[i].id           = (int)rec.id;
            docs[i].total_terms  = (int)rec.total_terms;
            docs[i].unique_terms = (int)rec.unique_terms;
            docs[i].content_len  = (long)rec.content_len;
            docs[i].content      = NULL; /* 重载索引时无需把原文全读入内存 */
            strncpy(docs[i].filename, rec.filename, DSIR_MAX_FILENAME - 1);
            strncpy(docs[i].filepath, rec.filepath, DSIR_MAX_FILENAME - 1);
        }
    }

    /* 3. 读取倒排索引区（使用尾插法保持原有链表顺序） */
    IndexEntry *head = NULL;
    IndexEntry *tail = NULL;
    int32_t loaded_postings = 0;

    for (int32_t i = 0; i < header.term_count; ++i) {
        uint16_t term_len = 0;
        if (fread(&term_len, sizeof(term_len), 1, fp) != 1 ||
            term_len >= DSIR_MAX_TERM) {
            herald9to7_freeindex(head); //#
            herald9to7_freedocs(docs, header.doc_count); //#
            fclose(fp);
            return DSIR_PERSIST_ERR_CORRUPT;
        }

        IndexEntry *entry = (IndexEntry *)calloc(1, sizeof(IndexEntry));
        if (entry == NULL) {
            herald9to7_freeindex(head); //#
            herald9to7_freedocs(docs, header.doc_count); //#
            fclose(fp);
            return DSIR_PERSIST_ERR_NOMEM;
        }

        if (term_len > 0 && fread(entry->term, 1, term_len, fp) != term_len) {
            free(entry);
            herald9to7_freeindex(head); //#
            herald9to7_freedocs(docs, header.doc_count); //#
            fclose(fp);
            return DSIR_PERSIST_ERR_CORRUPT;
        }
        entry->term[term_len] = '\0';

        int32_t p_count = 0;
        if (fread(&p_count, sizeof(p_count), 1, fp) != 1 || p_count < 0) {
            free(entry);
            herald9to7_freeindex(head); //#
            herald9to7_freedocs(docs, header.doc_count); //#
            fclose(fp);
            return DSIR_PERSIST_ERR_CORRUPT;
        }

        /* 挂入主链表（方便后续出错时由 persist_free_index 统一回收） */
        if (tail == NULL) {
            head = tail = entry;
        } else {
            tail->next = entry;
            tail = entry;
        }

        Posting *p_tail = NULL;
        for (int32_t j = 0; j < p_count; ++j) {
            DiskPostingRecord dpr;
            if (fread(&dpr, sizeof(dpr), 1, fp) != 1) {
                herald9to7_freeindex(head); //#
                herald9to7_freedocs(docs, header.doc_count); //#
                fclose(fp);
                return DSIR_PERSIST_ERR_CORRUPT;
            }

            Posting *p = (Posting *)malloc(sizeof(Posting));
            if (p == NULL) {
                herald9to7_freeindex(head); //#
                herald9to7_freedocs(docs, header.doc_count); //#
                fclose(fp);
                return DSIR_PERSIST_ERR_NOMEM;
            }
            p->doc_id = (int)dpr.doc_id;
            p->freq   = (int)dpr.freq;
            p->next   = NULL;

            if (p_tail == NULL) {
                entry->postings = p_tail = p;
            } else {
                p_tail->next = p;
                p_tail = p;
            }
            loaded_postings++;
        }
    }

    fclose(fp);

    /* 4. 校验投递记录总数是否与文件头一致 */
    if (loaded_postings != header.total_postings) {
        herald9to7_freeindex(head); //#
        herald9to7_freedocs(docs, header.doc_count); //#
        return DSIR_PERSIST_ERR_CORRUPT;
    }

    *out_docs       = docs;
    *out_doc_count  = (int)header.doc_count;
    *out_index_head = head;
    return DSIR_PERSIST_OK;
}