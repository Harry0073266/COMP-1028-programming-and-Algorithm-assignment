#ifndef DEMO_BACKEND_H
#define DEMO_BACKEND_H
#include "dsir_common.h"

/* 独立演示版的接口。接入小组项目时按组员的头文件调整。 */
Document *herald1to7(const char *list, int *count); //#
void herald1to7_freedocs(Document *docs, int count); //#
int herald3to7_build(Document *docs, int count, IndexEntry **head); //#
void herald3to7_free(IndexEntry *head); //#
/* 返回命中总数，-1 表示无有效词，-2 表示运行失败。 */
int herald4to7(const IndexEntry *head, int count, const char *query, //#
                Result *results, int limit);
#endif
