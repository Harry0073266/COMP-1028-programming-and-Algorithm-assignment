#ifndef DSIR_PERSISTENCE_H
#define DSIR_PERSISTENCE_H

#include "dsir_common.h"

/* 返回状态码 */
typedef enum {
    DSIR_PERSIST_OK             =  0, /* 成功 */
    DSIR_PERSIST_ERR_ARG        = -1, /* 参数无效 */
    DSIR_PERSIST_ERR_IO         = -2, /* 文件打开或读写失败 */
    DSIR_PERSIST_ERR_FORMAT     = -3, /* 魔数或版本号不匹配 */
    DSIR_PERSIST_ERR_CORRUPT    = -4, /* 文件截断或数据损坏 */
    DSIR_PERSIST_ERR_NOMEM      = -5  /* 动态内存分配失败 */
} PersistStatus;

/* 将当前文档元数据数组 + 倒排索引链表保存到二进制文件
 * 参数：
 *   filepath   - 输出文件路径（如 "index.idx"）
 *   docs       - 文档数组（可为 NULL，此时 doc_count 必须为 0）
 *   doc_count  - 文档数量
 *   index_head - 倒排索引链表头指针（可为 NULL，表示空索引）
 *   out_bytes  - 可选，输出写入的总字节数（传入 NULL 则忽略）
 */
PersistStatus herald9to7_save(const char *filepath, //#
                                 const Document *docs,
                                 int doc_count,
                                 const IndexEntry *index_head,
                                 long *out_bytes);

/* 从二进制文件重载文档元数据数组 + 倒排索引链表
 * 参数：
 *   filepath       - 输入文件路径
 *   out_docs       - 输出新分配的 Document 数组指针（调用方负责释放）
 *   out_doc_count  - 输出文档数量
 *   out_index_head - 输出新构建的 IndexEntry 链表头（调用方负责释放）
 * 注意：若加载中途出错，函数内部会自动清理已分配内存，保证无泄漏。
 */
PersistStatus herald9to7_load(const char *filepath, //#
                                 Document **out_docs,
                                 int *out_doc_count,
                                 IndexEntry **out_index_head);

/* 辅助释放函数：释放倒排索引链表及其所有 Posting 节点 */
void herald9to7_freeindex(IndexEntry *head); //#

/* 辅助释放函数：释放文档数组及其内部 content（若有） */
void herald9to7_freedocs(Document *docs, int doc_count); //#

/* 将错误码转为可读提示信息 */
const char *herald9to7_strerror(PersistStatus status); //#

#endif /* DSIR_PERSISTENCE_H */