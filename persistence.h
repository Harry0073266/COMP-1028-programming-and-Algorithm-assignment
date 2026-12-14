#ifndef DSIR_PERSISTENCE_H
#define DSIR_PERSISTENCE_H

#include "dsir_common.h"

//return status codes
typedef enum {
    DSIR_PERSIST_OK             =  0, //Success
    DSIR_PERSIST_ERR_ARG        = -1, //invalid argument
    DSIR_PERSIST_ERR_IO         = -2, //file open or read/write error
    DSIR_PERSIST_ERR_FORMAT     = -3, //magic number or version mismatch
    DSIR_PERSIST_ERR_CORRUPT    = -4, //file truncated or data corrupted
    DSIR_PERSIST_ERR_NOMEM      = -5  //Dynamic memory allocation failed
} PersistStatus;

// Save the document metadata array and inverted index linked list to a binary file.
//Parameters:
//filepath   - Output file path (e.g., "dsir_index.idx")
//docs       - Document array (may be NULL if doc_count is 0)
//doc_count  - Number of documents
//index_head - Head pointer of the inverted index linked list (may be NULL for empty index)
//out_bytes  - Optional; receives total bytes written (pass NULL to ignore)//
 
PersistStatus herald9to7_save(const char *filepath, //#
                                 const Document *docs,
                                 int doc_count,
                                 const IndexEntry *index_head,
                                 long *out_bytes);

//Reload the document metadata array and inverted index linked list from a binary file.
//Parameters:
//filepath       - Input file path
//out_docs       - Receives newly allocated Document array (caller must free)
//out_doc_count  - Receives number of documents
//out_index_head - Receives newly built IndexEntry linked list head (caller must free)
//Note: On error, all partially allocated memory is freed internally to prevent leaks.//
//
PersistStatus herald9to7_load(const char *filepath, //#
                                 Document **out_docs,
                                 int *out_doc_count,
                                 IndexEntry **out_index_head);

//helper function: free the inverted index linked list and all Posting nodes
void herald9to7_freeindex(IndexEntry *head); //#

//helper function: free the document array and any allocated content buffers
void herald9to7_freedocs(Document *docs, int doc_count); //#

//convert a status code into a human-readable error message
const char *herald9to7_strerror(PersistStatus status); //#

#endif /* DSIR_PERSISTENCE_H */
