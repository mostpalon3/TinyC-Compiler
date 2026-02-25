#include "symtable.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Scope *current_scope = NULL;
Scope *global_scope = NULL;

static unsigned int hash(const char *str) {
    unsigned int hash_value = 0;
    
    while (*str) {
        hash_value = hash_value * 31 + (*str);
        str++;
    }
    
    return hash_value % HASH_TABLE_SIZE;
}

void init_symtable() {
    current_scope = NULL;
    global_scope = NULL;
}

void cleanup_symtable() {
    while (current_scope) {
        scope_pop();
    }
}

void scope_push() {
    Scope *new_scope = (Scope*)malloc(sizeof(Scope));
    if (!new_scope) {
        fprintf(stderr, "Error: Memory allocation failed for scope\n");
        exit(1);
    }
    
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        new_scope->buckets[i] = NULL;
    }
    
    new_scope->parent = current_scope;
    
    current_scope = new_scope;
    
    if (!global_scope) {
        global_scope = new_scope;
    }
}

void scope_pop() {
    if (!current_scope) {
        fprintf(stderr, "Error: No scope to pop!\n");
        return;
    }
    
    Scope *old_scope = current_scope;
    current_scope = current_scope->parent;
    
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        Symbol *sym = old_scope->buckets[i];
        while (sym) {
            Symbol *next = sym->next;
            
            free(sym->name);
            if (sym->symbol_type == SYM_FUNC && sym->param_types) {
                free(sym->param_types);
            }
            free(sym);
            
            sym = next;
        }
    }
    
    free(old_scope);
}

Symbol* lookup_current_scope(const char *name) {
    if (!current_scope) {
        return NULL;
    }
    
    unsigned int index = hash(name);
    Symbol *sym = current_scope->buckets[index];
    
    while (sym) {
        if (strcmp(sym->name, name) == 0) {
            return sym;
        }
        sym = sym->next;
    }
    
    return NULL;
}

Symbol* lookup(const char *name) {
    Scope *scope = current_scope;
    
    while (scope) {
        unsigned int index = hash(name);
        Symbol *sym = scope->buckets[index];
        
        while (sym) {
            if (strcmp(sym->name, name) == 0) {
                return sym;
            }
            sym = sym->next;
        }
        
        scope = scope->parent;
    }
    
    return NULL;
}

int declare_var(const char *name, DataType type, int line_num) {
    if (lookup_current_scope(name)) {
        return 0;
    }
    
    Symbol *sym = (Symbol*)malloc(sizeof(Symbol));
    sym->name = strdup(name);
    sym->symbol_type = SYM_VAR;
    sym->data_type = type;
    sym->line_num = line_num;
    sym->is_array = 0;
    sym->array_size = 0;
    sym->param_count = 0;
    sym->param_types = NULL;
    sym->next = NULL;
    
    unsigned int index = hash(name);
    sym->next = current_scope->buckets[index];
    current_scope->buckets[index] = sym;
    
    return 1;
}

int declare_array(const char *name, DataType type, int size, int line_num) {
    if (lookup_current_scope(name)) {
        return 0;
    }
    
    Symbol *sym = (Symbol*)malloc(sizeof(Symbol));
    sym->name = strdup(name);
    sym->symbol_type = SYM_VAR;
    sym->data_type = type;
    sym->line_num = line_num;
    sym->is_array = 1;
    sym->array_size = size;
    sym->param_count = 0;
    sym->param_types = NULL;
    sym->next = NULL;
    
    unsigned int index = hash(name);
    sym->next = current_scope->buckets[index];
    current_scope->buckets[index] = sym;
    
    return 1;
}

int declare_func(const char *name, DataType return_type, 
                 DataType *param_types, int param_count, int line_num) {
    if (lookup_current_scope(name)) {
        return 0;
    }
    
    Symbol *sym = (Symbol*)malloc(sizeof(Symbol));
    sym->name = strdup(name);
    sym->symbol_type = SYM_FUNC;
    sym->data_type = return_type;
    sym->line_num = line_num;
    sym->is_array = 0;
    sym->array_size = 0;
    sym->param_count = param_count;
    
    if (param_count > 0) {
        sym->param_types = (DataType*)malloc(sizeof(DataType) * param_count);
        for (int i = 0; i < param_count; i++) {
            sym->param_types[i] = param_types[i];
        }
    } else {
        sym->param_types = NULL;
    }
    
    sym->next = NULL;
    
    unsigned int index = hash(name);
    sym->next = current_scope->buckets[index];
    current_scope->buckets[index] = sym;
    
    return 1;
}

int declare_param(const char *name, DataType type, int line_num) {
    if (lookup_current_scope(name)) {
        fprintf(stderr, "Error at line %d: Parameter '%s' already declared\n", 
                line_num, name);
        return 0;
    }
    
    Symbol *sym = (Symbol*)malloc(sizeof(Symbol));
    sym->name = strdup(name);
    sym->symbol_type = SYM_PARAM;
    sym->data_type = type;
    sym->line_num = line_num;
    sym->is_array = 0;
    sym->array_size = 0;
    sym->param_count = 0;
    sym->param_types = NULL;
    sym->next = NULL;
    
    unsigned int index = hash(name);
    sym->next = current_scope->buckets[index];
    current_scope->buckets[index] = sym;
    
    return 1;
}

void print_symbol(Symbol *sym) {
    printf("  %s: ", sym->name);
    
    if (sym->symbol_type == SYM_FUNC) {
        printf("function, returns %s", datatype_to_string(sym->data_type));
        printf(", %d param(s)", sym->param_count);
        if (sym->param_count > 0) {
            printf(" [");
            for (int i = 0; i < sym->param_count; i++) {
                printf("%s", datatype_to_string(sym->param_types[i]));
                if (i < sym->param_count - 1) printf(", ");
            }
            printf("]");
        }
    } else if (sym->is_array) {
        printf("array[%d] of %s", sym->array_size, datatype_to_string(sym->data_type));
    } else {
        printf("variable, type %s", datatype_to_string(sym->data_type));
        if (sym->symbol_type == SYM_PARAM) {
            printf(" (parameter)");
        }
    }
    
    printf(" (line %d)\n", sym->line_num);
}

void print_symtable() {
    printf("\n=== Symbol Table ===\n");
    
    if (!current_scope) {
        printf("(empty - no scopes)\n\n");
        return;
    }
    
    int scope_num = 0;
    Scope *scope = current_scope;
    
    while (scope) {
        if (scope == global_scope) {
            printf("\nScope %d (GLOBAL, parent: NULL):\n", scope_num);
        } else {
            printf("\nScope %d (parent: %p):\n", scope_num, (void*)scope->parent);
        }
        
        int count = 0;
        
        for (int i = 0; i < HASH_TABLE_SIZE; i++) {
            Symbol *sym = scope->buckets[i];
            while (sym) {
                printf("  [bucket %d] ", i);
                print_symbol(sym);
                sym = sym->next;
                count++;
            }
        }
        
        if (count == 0) {
            printf("  (empty)\n");
        } else {
            printf("  Total: %d symbol(s)\n", count);
        }
        
        scope = scope->parent;
        scope_num++;
    }
    
    printf("\n");
}
