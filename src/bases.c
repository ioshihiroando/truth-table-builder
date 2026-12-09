#include <stdlib.h>
#include <stddef.h>
#include <stdio.h>
#include "bases.h"
#include "truth-table.h"
#include "colors.h"

static int create_base_imps (
    const TruthTable *table,
    Implicant **implicants,
    size_t *count
);
static int find_new_imps(
    Imps *imps,
    Imps *prime_imps,
    size_t *prime_imps_capacity
);
static int add_new_imps(
    size_t *current,
    Implicant **new_imps,
    size_t *capacity,
    size_t bites,
    size_t mask
);


static int create_base_imps (
    const TruthTable *table,
    Implicant **implicants,
    size_t *count
) {
    size_t imps_cnt = 0;

    for (size_t i = 0; i < table->row_count; i++) {
        if (table->results[i]) {
            imps_cnt++;
        }
    }

    if (imps_cnt == 0) {
        *count = imps_cnt;
        return 0;
    }

    *implicants = malloc(imps_cnt * sizeof(Implicant));
    
    if (*implicants == NULL) {
        printf("Ошибка выделения памяти");
        return 1;
    }
    
    // Получение начальных имппликант
    for (size_t i = 0, current = 0; i < table->row_count; i++) {
        if (table->results[i]) {
            (*implicants)[current].bites = i;
            (*implicants)[current].mask = ((size_t)1 << table->var_count) - 1;
            current++;
        }
    }

    *count = imps_cnt;
    return 0;
}


int find_simple_implicants(
    const TruthTable *table,
    Imps *result
) {
    Implicant *implicants = NULL;

    size_t imps_count = 0;
    if (create_base_imps(table, &implicants, &imps_count)) {
        return 1;
    }

    if (imps_count == 0) {
        result->imps_count = 0;
        free(implicants);
        return 0;
    }

    Imps imps = {imps_count, implicants};

    Implicant *prime_implicants = NULL;
    size_t prime_imps_capacity = 0;
    Imps prime_imps = {0, prime_implicants};

    while (imps.imps_count > 0) {
        if (find_new_imps(
            &imps,
            &prime_imps,
            &prime_imps_capacity
        )) {
            free(prime_imps.implicants);
            free(imps.implicants);
            return 1;
        }
    }

    *result = prime_imps;
    free(imps.implicants);
    return 0;
}

static int find_new_imps(
    Imps *imps,
    Imps *prime_imps,
    size_t *prime_imps_capacity
) {
    Implicant *new_imps = malloc(imps->imps_count * sizeof(Implicant));
    if (new_imps == NULL) {
        return 1;
    }

    int *added = calloc(imps->imps_count, sizeof(int));
    if (added == NULL) {
        free(new_imps);
        return 1;
    }
    
    size_t capacity = imps->imps_count;
    size_t current = 0;

    for (size_t i = 0; i < imps->imps_count; i++) {
        for (size_t j = i+1; j < imps->imps_count; j++) {
            if (imps->implicants[i].mask != imps->implicants[j].mask) {
                continue;
            }
            size_t diff = (imps->implicants[i].bites ^ imps->implicants[j].bites) & imps->implicants[i].mask;
            
            if (diff != 0 && (diff & (diff - 1)) == 0) {
                size_t mask = imps->implicants[i].mask & ~diff;
                size_t bites = imps->implicants[i].bites & mask;
                
                if (add_new_imps(
                    &current,
                    &new_imps,
                    &capacity,
                    bites,
                    mask                
                )) {
                    free(added);
                    free(new_imps);
                    return 1;
                }

                added[i] = 1;
                added[j] = 1;
            }
        }
    }

    for (size_t i = 0; i < imps->imps_count; i++) {
        if (added[i] == 0) {
            if (add_new_imps(
                &(prime_imps->imps_count),
                &(prime_imps->implicants),
                prime_imps_capacity,
                imps->implicants[i].bites,
                imps->implicants[i].mask            
                )) {
                    free(added);
                    free(new_imps);
                    return 1;
                }
        }
    }

    free(imps->implicants);
    free(added);

    imps->implicants = new_imps;
    imps->imps_count = current;
    return 0;
}

static int add_new_imps(
    size_t *current,
    Implicant **new_imps,
    size_t *capacity,
    size_t bites,
    size_t mask
) {
    bites &= mask;

    for (size_t k = 0; k < *current; k++) {
        if ((*new_imps)[k].bites == bites && (*new_imps)[k].mask == mask) {
            return 0;
        }
    }

    if (*current >= *capacity) {
        size_t new_capacity = *capacity == 0 ? 8 : *capacity*2;
        Implicant *temp = realloc(*new_imps, new_capacity * sizeof(**new_imps));

        if (temp == NULL) {
            return 1;
        }

        *new_imps = temp;
        *capacity = new_capacity;
    }

    (*new_imps)[*current].bites = bites;
    (*new_imps)[*current].mask = mask;

    (*current)++;
    return 0;
}

void print_dnf(
    const Imps *prime_imps,
    const char variables[26],
    const size_t var_count
    ) {
    printf("Вывод через базис {&, |, !}:\n");

    if (prime_imps->imps_count == 0) {
        printf(GREEN "%c" RESET " & " RED "!%c" RESET"\n",
            variables[0] != 0 ? variables[0] : 'X',
            variables[0] != 0 ? variables[0] : 'X');
        return;
    }

    for (size_t cur_imp = 0; cur_imp < prime_imps->imps_count; cur_imp++) {
        if (prime_imps->implicants[cur_imp].mask == 0) {
            printf(GREEN "%c" RESET " | " RED "!%c" RESET"\n",
            variables[0] != 0 ? variables[0] : 'X',
            variables[0] != 0 ? variables[0] : 'X');
            return;
        }
    }

    for (size_t cur_imp = 0; cur_imp < prime_imps->imps_count; cur_imp++) {
        for (size_t i = 0; i < var_count; i++) {
            if ((prime_imps->implicants[cur_imp].mask >> (var_count - i - 1)) & 1) {
                if ((prime_imps->implicants[cur_imp].bites >> (var_count - i - 1)) & 1) {
                    printf(GREEN "%c" RESET, variables[i]);
                } else {
                    printf(RED "!%c" RESET, variables[i]);
                }

                if (((((size_t)1 << (var_count - i - 1)) - 1) & prime_imps->implicants[cur_imp].mask) != 0) {
                    printf(" & ");
                }
            }
        }

        if (cur_imp != (prime_imps->imps_count - 1)) {
            printf(" | ");
        }
    }
    printf("\n");
}

static void print_nor_zero(char var) {
    printf("(" BLUE "%c" RESET " # (" BLUE "%c" RESET " # " BLUE "%c" RESET "))",
        var, var, var);
}

static void print_nor_literal(char var, int neg) {
    if (neg) {
        printf("(" BLUE "%c" RESET " # " BLUE "%c" RESET ")", var, var);
    } else {
        printf(BLUE "%c" RESET, var);
    }
}

static void print_nor_term(
    Implicant imp,
    const char variables[26],
    size_t var_count,
    char zero_var
) {
    size_t i = 0;
    size_t bit = (size_t)1 << (var_count - 1);

    while ((imp.mask & bit) == 0) {
        bit >>= 1;
        i++;
    }

    int neg = (imp.bites & bit) == 0;
    imp.mask &= ~bit;

    if (imp.mask == 0) {
        print_nor_literal(variables[i], neg);
        return;
    }

    printf("(");
    print_nor_literal(variables[i], !neg);
    printf(" # (");
    print_nor_term(imp, variables, var_count, zero_var);
    printf(" # ");
    print_nor_zero(zero_var);
    printf("))");
}

static void print_nor_terms(
    const Implicant *implicants,
    size_t imps_count,
    const char variables[26],
    size_t var_count,
    char zero_var
) {
    if (imps_count == 1) {
        print_nor_term(implicants[0], variables, var_count, zero_var);
        return;
    }

    size_t middle = imps_count / 2;

    printf("((");
    print_nor_terms(implicants, middle, variables, var_count, zero_var);
    printf(" # ");
    print_nor_terms(implicants + middle, imps_count - middle,
        variables, var_count, zero_var);
    printf(") # ");
    print_nor_zero(zero_var);
    printf(")");
}

void print_nor(
    const Imps *prime_imps,
    const char variables[26],
    size_t var_count
) {
    printf("Вывод через базис {#}:\n");

    char var = var_count != 0 ? variables[0] : 'X';

    if (prime_imps->imps_count == 0) {
        print_nor_zero(var);
        printf("\n");
        return;
    }

    for (size_t cur_imp = 0; cur_imp < prime_imps->imps_count; cur_imp++) {
        if (prime_imps->implicants[cur_imp].mask == 0) {
            print_nor_zero(var);
            printf(" # ");
            print_nor_zero(var);
            printf("\n");
            return;
        }
    }

    print_nor_terms(prime_imps->implicants, prime_imps->imps_count,
        variables, var_count, var);
    printf("\n");
}

static void print_nand_one(char var) {
    printf("(" BLUE "%c" RESET " / (" BLUE "%c" RESET " / " BLUE "%c" RESET "))",
        var, var, var);
}

static void print_nand_literal(char var, int neg) {
    if (neg) {
        printf("(" BLUE "%c" RESET " / " BLUE "%c" RESET ")", var, var);
    } else {
        printf(BLUE "%c" RESET, var);
    }
}

static void print_nand_term(
    Implicant imp,
    const char variables[26],
    size_t var_count,
    char one_var
) {
    size_t i = 0;
    size_t bit = (size_t)1 << (var_count - 1);

    while ((imp.mask & bit) == 0) {
        bit >>= 1;
        i++;
    }

    int neg = (imp.bites & bit) == 0;
    imp.mask &= ~bit;

    if (imp.mask == 0) {
        print_nand_literal(variables[i], neg);
        return;
    }

    printf("((");
    print_nand_literal(variables[i], neg);
    printf(" / ");
    print_nand_term(imp, variables, var_count, one_var);
    printf(") / ");
    print_nand_one(one_var);
    printf(")");
}

static void print_nand_terms(
    const Implicant *implicants,
    size_t imps_count,
    const char variables[26],
    size_t var_count,
    char one_var
) {
    if (imps_count == 1) {
        print_nand_term(implicants[0], variables, var_count, one_var);
        return;
    }

    size_t middle = imps_count / 2;

    printf("((");
    print_nand_terms(implicants, middle, variables, var_count, one_var);
    printf(" / ");
    print_nand_one(one_var);
    printf(") / (");
    print_nand_terms(implicants + middle, imps_count - middle,
        variables, var_count, one_var);
    printf(" / ");
    print_nand_one(one_var);
    printf("))");
}

void print_nand(
    const Imps *prime_imps,
    const char variables[26],
    size_t var_count
) {
    printf("Вывод через базис {/}:\n");

    char var = var_count != 0 ? variables[0] : 'X';

    if (prime_imps->imps_count == 0) {
        print_nand_one(var);
        printf(" / ");
        print_nand_one(var);
        printf("\n");
        return;
    }

    for (size_t cur_imp = 0; cur_imp < prime_imps->imps_count; cur_imp++) {
        if (prime_imps->implicants[cur_imp].mask == 0) {
            print_nand_one(var);
            printf("\n");
            return;
        }
    }

    print_nand_terms(prime_imps->implicants, prime_imps->imps_count,
        variables, var_count, var);
    printf("\n");
}

int print_zhegalkin(
    const int *results,
    const char variables[26],
    const size_t var_count
    ) {
    printf("Вывод через базис {^,&,1}:\n");
    size_t row_count = (size_t)1 << var_count;
    int was_first = 0;

    int *current_res = calloc(row_count - 1, sizeof(int));

    if (current_res == NULL) {
        printf("Ошибка выделения памяти\n");
        return 1;
    }

    if (results[0] == 1) {
        printf(BLUE"1"RESET);
        was_first = 1;
    }

    for (size_t j = 0; j < (row_count - (size_t)1); j++) {
        current_res[j] = results[j] ^ results[j + (size_t)1];
    }

    for (size_t i = 1; i < row_count; i++) {
        if (current_res[0] == 1) {
            if (was_first) {
                printf(" ^ ");
            }

            was_first = 1;

            for (size_t j = 0; j < var_count; j++) {
                if ((i >> (var_count - j - 1)) & 1) {
                    printf(BLUE"%c"RESET, variables[j]);

                    if ((((size_t)1 << (var_count - j - 1)) - 1) & i) {
                        printf(" & ");
                    }
                }
            }
        }

        if (i == (row_count - 1)) {
            break;
        }
        int *next_res = calloc(row_count - i - 1, sizeof(int));
        if (next_res == NULL) {
            printf("Ошибка выделения памяти\n");
            free(current_res);
            return 1;
        }

        for (size_t k = 0; k < (row_count - i - 1); k++) {
            next_res[k] = current_res[k] ^ current_res[k + (size_t)1];
        }

        free(current_res);
        current_res = next_res;
    }

    if (!was_first) {
        printf(BLUE"1"RESET" ^ "BLUE"1"RESET);
    }

    free(current_res);
    printf("\n");
    return 0;
}

