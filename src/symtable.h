#ifndef SYMTABLE_H
#define SYMTABLE_H

#include "ast.h"

#define HASH_TABLE_SIZE 128

typedef enum {
    SYM_VAR,
    SYM_FUNC,
    SYM_PARAM
} SymbolType;

typedef struct Symbol {
    char *name;
    SymbolType symbol_type;
    DataType data_type;
    int line_num;
    int is_array;
    int array_size;
    int param_count;
    DataType *param_types;
    struct Symbol *next;
} Symbol;

typedef struct Scope {
    Symbol *buckets[HASH_TABLE_SIZE];
    struct Scope *parent;
} Scope;

extern Scope *current_scope;
extern Scope *global_scope;

void init_symtable();

void cleanup_symtable();

void scope_push();

void scope_pop();

int declare_var(const char *name, DataType type, int line_num);

int declare_array(const char *name, DataType type, int size, int line_num);

int declare_func(const char *name, DataType return_type, 
                 DataType *param_types, int param_count, int line_num);

int declare_param(const char *name, DataType type, int line_num);

Symbol* lookup(const char *name);

Symbol* lookup_current_scope(const char *name);

void print_symtable();

void print_symbol(Symbol *sym);

#endif
