#ifndef BASES_H
#define BASES_H

#include <stddef.h>
#include "truth-table.h"

typedef struct {
    size_t bites;
    size_t mask;
} Implicant;


typedef struct {
    size_t imps_count;
    Implicant *implicants;
} Imps;


int find_simple_implicants(
    const TruthTable *table,
    Imps *result
);

void print_dnf(
    const Imps *prime_imps,
    const char variables[26],
    size_t var_count
    );

void print_nor(
    const Imps *prime_imps,
    const char variables[26],
    size_t var_count
);

void print_nand(
    const Imps *prime_imps,
    const char variables[26],
    size_t var_count
);

int print_zhegalkin(
    const int *results,
    const char variables[26],
    size_t var_count
    );

#endif