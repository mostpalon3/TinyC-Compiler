/* 
 * ============================================================================
 * THREE-ADDRESS CODE (TAC) GENERATOR - IMPLEMENTATION
 * ============================================================================
 * 
 * Generates intermediate code (TAC) from the validated AST.
 * 
 * COMPILATION PIPELINE:
 * Source → Lexer → Parser → AST → Semantic → [TAC] → Optimizer → Assembly
 * 
 * ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "codegen.h"
#include "ast.h"

/* ============================================================================
 * INITIALIZATION
 * ============================================================================
 */

TACCode* tac_init(void) {
    TACCode *code = (TACCode*)malloc(sizeof(TACCode));
    code->head = NULL;
    code->tail = NULL;
    code->temp_count = 0;
    code->label_count = 0;
    return code;
}

void tac_free(TACCode *code) {
    TACInstruction *current = code->head;
    while (current) {
        TACInstruction *next = current->next;
        if (current->arg1) free(current->arg1);
        if (current->arg2) free(current->arg2);
        if (current->result) free(current->result);
        free(current);
        current = next;
    }
    free(code);
}

/* ============================================================================
 * TEMPORARY & LABEL GENERATION
 * ============================================================================
 */

char* new_temp(TACCode *code) {
    char *temp = (char*)malloc(20);
    snprintf(temp, 20, "t%d", ++code->temp_count);
    return temp;
}

char* new_label(TACCode *code) {
    char *label = (char*)malloc(20);
    snprintf(label, 20, "L%d", ++code->label_count);
    return label;
}

/* ============================================================================
 * INSTRUCTION EMISSION
 * ============================================================================
 */

void emit(TACCode *code, TACOp op, char *arg1, char *arg2, char *result) {
    TACInstruction *inst = (TACInstruction*)malloc(sizeof(TACInstruction));
    
    inst->op = op;
    inst->arg1 = arg1 ? strdup(arg1) : NULL;
    inst->arg2 = arg2 ? strdup(arg2) : NULL;
    inst->result = result ? strdup(result) : NULL;
    inst->next = NULL;
    
    /* Append to list */
    if (code->tail) {
        code->tail->next = inst;
    } else {
        code->head = inst;
    }
    code->tail = inst;
}

/* ============================================================================
 * EXPRESSION CODE GENERATION
 * ============================================================================
 */

char* gen_expr(TACCode *code, ASTNode *node) {
    if (!node) return NULL;
    
    switch (node->type) {
        case NODE_INT_LITERAL: {
            char *value = (char*)malloc(20);
            snprintf(value, 20, "%d", node->data.int_value);
            return value;
        }
        
        case NODE_FLOAT_LITERAL: {
            char *value = (char*)malloc(20);
            snprintf(value, 20, "%.2f", node->data.float_value);
            return value;
        }
        
        case NODE_IDENTIFIER: {
            return strdup(node->data.string_value);
        }
        
        case NODE_BINARY_OP: {
            char *left = gen_expr(code, node->children[0]);
            char *right = gen_expr(code, node->children[1]);
            char *result = new_temp(code);
            
            switch (node->data.op) {
                case '+':  emit(code, TAC_ADD, left, right, result); break;
                case '-':  emit(code, TAC_SUB, left, right, result); break;
                case '*':  emit(code, TAC_MUL, left, right, result); break;
                case '/':  emit(code, TAC_DIV, left, right, result); break;
                case '<':  emit(code, TAC_LT,  left, right, result); break;
                case '>':  emit(code, TAC_GT,  left, right, result); break;
                case 'l':  emit(code, TAC_LE,  left, right, result); break; /* <= */
                case 'g':  emit(code, TAC_GE,  left, right, result); break; /* >= */
                case 'e':  emit(code, TAC_EQ,  left, right, result); break; /* == */
                case 'n':  emit(code, TAC_NE,  left, right, result); break; /* != */
                case '&':  emit(code, TAC_AND, left, right, result); break; /* && */
                case '|':  emit(code, TAC_OR,  left, right, result); break; /* || */
                default:
                    fprintf(stderr, "Unknown binary operator: %c\n", node->data.op);
                    break;
            }
            
            return result;
        }
        
        case NODE_UNARY_OP: {
            char *operand = gen_expr(code, node->children[0]);
            char *result = new_temp(code);
            
            switch (node->data.op) {
                case '-':  emit(code, TAC_NEG, operand, NULL, result); break;
                case '!':  emit(code, TAC_NOT, operand, NULL, result); break;
                default:
                    fprintf(stderr, "Unknown unary operator: %c\n", node->data.op);
                    break;
            }
            
            return result;
        }
        
        case NODE_ASSIGN: {
            char *lhs = node->children[0]->data.string_value;
            char *rhs = gen_expr(code, node->children[1]);
            emit(code, TAC_ASSIGN, rhs, NULL, lhs);
            return lhs;
        }
        
        case NODE_FUNC_CALL: {
            char *func_name = node->data.string_value;
            
            /* Generate PARAM for each argument */
            for (int i = 0; i < node->child_count; i++) {
                char *arg = gen_expr(code, node->children[i]);
                emit(code, TAC_PARAM, arg, NULL, NULL);
            }
            
            /* Generate CALL */
            char *result = new_temp(code);
            char num_params[20];
            snprintf(num_params, 20, "%d", node->child_count);
            emit(code, TAC_CALL, func_name, num_params, result);
            
            return result;
        }
        
        default:
            return NULL;
    }
}

/* ============================================================================
 * STATEMENT CODE GENERATION
 * ============================================================================
 */

void gen_stmt(TACCode *code, ASTNode *node) {
    if (!node) return;
    
    switch (node->type) {
        case NODE_COMPOUND_STMT: {
            for (int i = 0; i < node->child_count; i++) {
                gen_stmt(code, node->children[i]);
            }
            break;
        }
        
        case NODE_EXPR_STMT: {
            if (node->child_count > 0) {
                gen_expr(code, node->children[0]);
            }
            break;
        }
        
        case NODE_IF_STMT: {
            char *cond = gen_expr(code, node->children[0]);
            char *end_label = new_label(code);
            
            emit(code, TAC_IF_FALSE_GOTO, cond, NULL, end_label);
            gen_stmt(code, node->children[1]);
            emit(code, TAC_LABEL, NULL, NULL, end_label);
            break;
        }
        
        case NODE_IF_ELSE_STMT: {
            char *cond = gen_expr(code, node->children[0]);
            char *else_label = new_label(code);
            char *end_label = new_label(code);
            
            emit(code, TAC_IF_FALSE_GOTO, cond, NULL, else_label);
            gen_stmt(code, node->children[1]);
            emit(code, TAC_GOTO, NULL, NULL, end_label);
            emit(code, TAC_LABEL, NULL, NULL, else_label);
            gen_stmt(code, node->children[2]);
            emit(code, TAC_LABEL, NULL, NULL, end_label);
            break;
        }
        
        case NODE_WHILE_STMT: {
            char *start_label = new_label(code);
            char *end_label = new_label(code);
            
            emit(code, TAC_LABEL, NULL, NULL, start_label);
            char *cond = gen_expr(code, node->children[0]);
            emit(code, TAC_IF_FALSE_GOTO, cond, NULL, end_label);
            gen_stmt(code, node->children[1]);
            emit(code, TAC_GOTO, NULL, NULL, start_label);
            emit(code, TAC_LABEL, NULL, NULL, end_label);
            break;
        }
        
        case NODE_FOR_STMT: {
            if (node->children[0]) gen_expr(code, node->children[0]);
            
            char *start_label = new_label(code);
            char *end_label = new_label(code);
            
            emit(code, TAC_LABEL, NULL, NULL, start_label);
            
            if (node->children[1]) {
                char *cond = gen_expr(code, node->children[1]);
                emit(code, TAC_IF_FALSE_GOTO, cond, NULL, end_label);
            }
            
            gen_stmt(code, node->children[3]);
            
            if (node->children[2]) gen_expr(code, node->children[2]);
            
            emit(code, TAC_GOTO, NULL, NULL, start_label);
            emit(code, TAC_LABEL, NULL, NULL, end_label);
            break;
        }
        
        case NODE_RETURN_STMT: {
            if (node->child_count > 0) {
                char *retval = gen_expr(code, node->children[0]);
                emit(code, TAC_RETURN, retval, NULL, NULL);
            } else {
                emit(code, TAC_RETURN, NULL, NULL, NULL);
            }
            break;
        }
        
        default:
            break;
    }
}

/* ============================================================================
 * DECLARATION CODE GENERATION
 * ============================================================================
 */

void gen_decl(TACCode *code, ASTNode *node) {
    if (!node) return;
    
    switch (node->type) {
        case NODE_VAR_DECL: {
            if (node->child_count > 0 && node->children[0]) {
                char *var_name = node->data.string_value;
                char *init_value = gen_expr(code, node->children[0]);
                emit(code, TAC_ASSIGN, init_value, NULL, var_name);
            }
            break;
        }
        
        case NODE_FUNC_DECL: {
            char *func_name = node->data.string_value;
            
            emit(code, TAC_FUNC_START, func_name, NULL, NULL);
            
            /* Generate body */
            ASTNode *body = node->children[node->child_count - 1];
            gen_stmt(code, body);
            
            emit(code, TAC_FUNC_END, func_name, NULL, NULL);
            break;
        }
        
        default:
            break;
    }
}

/* ============================================================================
 * PROGRAM CODE GENERATION
 * ============================================================================
 */

void gen_program(TACCode *code, ASTNode *root) {
    if (!root || root->type != NODE_PROGRAM) {
        fprintf(stderr, "Error: Root must be NODE_PROGRAM\n");
        return;
    }
    
    for (int i = 0; i < root->child_count; i++) {
        gen_decl(code, root->children[i]);
    }
}

/* ============================================================================
 * TAC OUTPUT
 * ============================================================================
 */

const char* tac_op_to_string(TACOp op) {
    switch (op) {
        case TAC_ADD: return "+";
        case TAC_SUB: return "-";
        case TAC_MUL: return "*";
        case TAC_DIV: return "/";
        case TAC_NEG: return "neg";
        case TAC_EQ:  return "==";
        case TAC_NE:  return "!=";
        case TAC_LT:  return "<";
        case TAC_LE:  return "<=";
        case TAC_GT:  return ">";
        case TAC_GE:  return ">=";
        case TAC_AND: return "&&";
        case TAC_OR:  return "||";
        case TAC_NOT: return "!";
        case TAC_ASSIGN: return "=";
        default: return "?";
    }
}

void print_tac(TACCode *code) {
    printf("\n=== TAC ===\n\n");
    
    TACInstruction *inst = code->head;
    int line_num = 1;
    
    while (inst) {
        printf("%3d: ", line_num++);
        
        switch (inst->op) {
            case TAC_LABEL:
                printf("%s:", inst->result);
                break;
                
            case TAC_ASSIGN:
                printf("%s = %s", inst->result, inst->arg1);
                break;
                
            case TAC_ADD: case TAC_SUB: case TAC_MUL: case TAC_DIV:
            case TAC_EQ: case TAC_NE: case TAC_LT: case TAC_LE:
            case TAC_GT: case TAC_GE: case TAC_AND: case TAC_OR:
                printf("%s = %s %s %s", 
                       inst->result, inst->arg1, tac_op_to_string(inst->op), inst->arg2);
                break;
                
            case TAC_NEG: case TAC_NOT:
                printf("%s = %s %s", 
                       inst->result, tac_op_to_string(inst->op), inst->arg1);
                break;
                
            case TAC_GOTO:
                printf("goto %s", inst->result);
                break;
                
            case TAC_IF_GOTO:
                printf("if %s goto %s", inst->arg1, inst->result);
                break;
                
            case TAC_IF_FALSE_GOTO:
                printf("if_false %s goto %s", inst->arg1, inst->result);
                break;
                
            case TAC_PARAM:
                printf("param %s", inst->arg1);
                break;
                
            case TAC_CALL:
                printf("%s = call %s, %s", inst->result, inst->arg1, inst->arg2);
                break;
                
            case TAC_RETURN:
                if (inst->arg1) {
                    printf("return %s", inst->arg1);
                } else {
                    printf("return");
                }
                break;
                
            case TAC_FUNC_START:
                printf("\nBEGIN FUNCTION %s", inst->arg1);
                break;
                
            case TAC_FUNC_END:
                printf("END FUNCTION %s\n", inst->arg1);
                break;
                
            default:
                printf("UNKNOWN");
                break;
        }
        
        printf("\n");
        inst = inst->next;
    }
    
}
