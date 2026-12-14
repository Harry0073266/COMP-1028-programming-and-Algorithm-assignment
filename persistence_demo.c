//Example:Save index
long bytes = 0;
PersistStatus st = herald9to7_save("dsir_index.idx", docs, doc_count, index_head, &bytes); //#
if (st == DSIR_PERSIST_OK) {
    printf("Index saved successfully (%ld bytes).\n", bytes);
} else {
    printf("Save failed: %s\n", herald9to7_strerror(st)); //#
}

//Example:Reload index(free old data before replacing)
Document *new_docs = NULL;
IndexEntry *new_index = NULL;
int new_doc_count = 0;
st = herald9to7_load("dsir_index.idx", &new_docs, &new_doc_count, &new_index); //#
if (st == DSIR_PERSIST_OK) {
    herald9to7_freedocs(docs, doc_count); //#
    herald9to7_freeindex(index_head); //#
    docs = new_docs;
    doc_count = new_doc_count;
    index_head = new_index;
    printf("Index reloaded: %d documents.\n", doc_count);
} else {
    printf("Load failed: %s\n", herald9to7_strerror(st)); //#
}
