#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include "symtable.h"
#include "ast.h"
#include "semantic.h"
#include "codegen.h"

extern char *token_log_buf;

extern int yyparse(void);
extern FILE *yyin;
extern ASTNode *ast_root;

void print_usage(const char *program_name) {
    fprintf(stderr, "TinyC Compiler - Three-Address Code Generator\n");
    fprintf(stderr, "==============================================\n\n");
    fprintf(stderr, "Usage: %s <input_file.tc> [options]\n\n", program_name);
    fprintf(stderr, "Options:\n");
    fprintf(stderr, "  -o <file>    Write TAC output to <file> (default: stdout)\n");
    fprintf(stderr, "  --keep       Keep generated output.c and output binary\n");
    fprintf(stderr, "  -h, --help   Show this help message\n\n");
    fprintf(stderr, "Examples:\n");
    fprintf(stderr, "  %s program.tc              # Print TAC to stdout\n", program_name);
    fprintf(stderr, "  %s program.tc -o out.tac   # Save TAC to out.tac\n\n", program_name);
    exit(1);
}

int write_tac_to_file(TACCode *tac, const char *filename) {
    FILE *outfile = fopen(filename, "w");
    if (!outfile) {
        fprintf(stderr, "Error: Cannot create output file '%s'\n", filename);
        return 1;
    }
    
    FILE *saved_stdout = stdout;
    stdout = outfile;
    
    print_tac(tac);
    
    stdout = saved_stdout;
    fclose(outfile);
    
    printf("✓ TAC written to: %s\n", filename);
    return 0;
}

int main(int argc, char **argv) {
    char *input_filename = NULL;
    char *output_filename = NULL;
    int keep_files = 0;
    
    if (argc < 2) {
        fprintf(stderr, "Error: No input file specified\n\n");
        print_usage(argv[0]);
    }
    
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
        } else if (strcmp(argv[i], "--keep") == 0) {
            keep_files = 1;
        } else if (strcmp(argv[i], "-o") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: -o requires an output filename\n\n");
                print_usage(argv[0]);
            }
            output_filename = argv[++i];
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "Error: Unknown option '%s'\n\n", argv[i]);
            print_usage(argv[0]);
        } else {
            if (input_filename) {
                fprintf(stderr, "Error: Multiple input files specified\n\n");
                print_usage(argv[0]);
            }
            input_filename = argv[i];
        }
    }
    
    if (!input_filename) {
        fprintf(stderr, "Error: No input file specified\n\n");
        print_usage(argv[0]);
    }
    
    FILE *input = fopen(input_filename, "r");
    if (!input) {
        fprintf(stderr, "❌ Error: Cannot open input file '%s'\n", input_filename);
        fprintf(stderr, "   Please check that the file exists and is readable.\n");
        return 1;
    }
    
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║              TinyC Compiler - Version 1.0                 ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf("\n");
    printf("Input:  %s\n", input_filename);
    if (output_filename) {
        printf("Output: %s\n", output_filename);
    } else {
        printf("Output: <stdout>\n");
    }
    printf("\n");
    
    printf("[ 1/5 ] Lexical & Syntax Analysis...\n");
    
    yyin = input;
    
    init_symtable();
    
    int parse_result = yyparse();
    
    if (parse_result != 0) {
        printf("        ❌ Parsing failed with syntax errors\n\n");
        cleanup_symtable();
        fclose(input);
        return 1;
    }
    
    printf("        ✓ Parsing successful! AST built.\n\n");

    printf("\n=== TOKENS ===\n\n");
    printf("%-14s  %-24s  %s\n", "TOKEN", "VALUE", "LOCATION");
    printf("%-14s  %-24s  %s\n", "--------------", "------------------------", "--------");
    if (token_log_buf && token_log_buf[0]) {
        printf("%s", token_log_buf);
    } else {
        printf("(no tokens)\n");
    }

    printf("\n=== AST ===\n\n");
    print_ast(ast_root, 0);
    printf("\n");
    
    printf("[ 2/5 ] Semantic Analysis...\n");
    
    int semantic_result = analyze_semantic(ast_root);
    
    if (semantic_result != 0) {
        printf("        ❌ Semantic analysis failed\n\n");
        free_ast(ast_root);
        cleanup_symtable();
        fclose(input);
        return 1;
    }
    
    printf("        ✓ Type checking passed, symbols resolved.\n\n");
    
    printf("[ 3/5 ] Code Generation (TAC)...\n");
    
    TACCode *tac = tac_init();
    if (!tac) {
        fprintf(stderr, "        ❌ Failed to initialize TAC generator\n\n");
        free_ast(ast_root);
        cleanup_symtable();
        fclose(input);
        return 1;
    }
    
    gen_program(tac, ast_root);
    
    printf("        ✓ Three-Address Code generated.\n\n");
    
    printf("[ 3/5 ] (cont.) Printing TAC...\n\n");

    if (output_filename) {
        if (write_tac_to_file(tac, output_filename) != 0) {
            tac_free(tac);
            free_ast(ast_root);
            cleanup_symtable();
            fclose(input);
            return 1;
        }
    } else {
        printf("\n");
        print_tac(tac);
    }

    /* ── Phase 4: Generate C source ─────────────────────────────────────── */
    printf("\n[ 4/5 ] Generating C Code...\n");

    const char *c_outfile = "./output.c";
    int gen_ok = generate_c_code(tac, ast_root, c_outfile);

    if (gen_ok != 0) {
        printf("        ❌ Failed to generate output.c\n\n");
        tac_free(tac);
        free_ast(ast_root);
        cleanup_symtable();
        fclose(input);
        return 1;
    }

    printf("        ✓ output.c written successfully.\n\n");

    /* ── Phase 5: Compile & Run ──────────────────────────────────────────── */
    printf("[ 5/5 ] Compiling & Running...\n");

    /* Check gcc availability */
    FILE *which_gcc = popen("which gcc 2>/dev/null", "r");
    char gcc_path[256] = {0};
    if (which_gcc) {
        fgets(gcc_path, sizeof(gcc_path), which_gcc);
        pclose(which_gcc);
        /* Trim newline */
        size_t len = strlen(gcc_path);
        if (len > 0 && gcc_path[len-1] == '\n') gcc_path[len-1] = '\0';
    }

    if (gcc_path[0] == '\0') {
        printf("        ⚠  gcc not found on PATH.\n");
        printf("           You can compile manually:\n");
        printf("             gcc -o output output.c && ./output\n\n");
    } else {
        /* Compile */
        int compile_ret = system("gcc -o ./output ./output.c 2>&1");
        if (compile_ret != 0) {
            printf("        ❌ gcc compilation failed (exit %d)\n\n", compile_ret);
        } else {
            printf("        ✓ Compiled successfully.\n");
            printf("        Running ./output ...\n\n");

            /* Run and capture output */
            FILE *run = popen("./output", "r");
            if (!run) {
                printf("        ❌ Failed to run ./output\n\n");
            } else {
                char run_buf[4096] = {0};
                size_t nread = fread(run_buf, 1, sizeof(run_buf) - 1, run);
                int exit_status = pclose(run);
                int prog_ret = WIFEXITED(exit_status) ? WEXITSTATUS(exit_status) : -1;

                printf("=== PROGRAM OUTPUT ===\n\n");
                if (nread == 0) {
                    printf("(program produced no output)\n");
                } else {
                    printf("%s", run_buf);
                }
                printf("\n");

                if (prog_ret != 0) {
                    printf("        ✗ Program exited with code: %d\n\n", prog_ret);
                } else {
                    printf("        ✓ Program exited successfully (code 0).\n\n");
                }
            }
        }

        /* Cleanup unless --keep */
        if (!keep_files) {
            unlink("./output.c");
            unlink("./output");
        } else {
            printf("        (--keep: output.c and output binary preserved)\n\n");
        }
    }

    tac_free(tac);
    free_ast(ast_root);
    cleanup_symtable();
    fclose(input);
    
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║              ✅ Compilation Successful!                    ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    
    return 0;
}
