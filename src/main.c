#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include "file.h"
#include "rpn-parser.h"
#include "variables.h"
#include "evaluator.h"
#include "truth-table.h"
#include "normal-forms.h"
#include "fictitious-variables.h"
#include "bases.h"
#include "colors.h"

int main(const int argc, char *argv[]) {
    /*
    argc - количество аргументов командной строки
    argv - массив значений аргументов командной строки
    */
    if (argc < 2) {
        printf("Укажите путь к файлу\n");
        return 1;
    }

    char *formula = read_file(argv[1]);

    if (formula == NULL) {
        printf("Ошибка чтения файла\n");
        return 1;
    }

    RPN rpn = parse_formula(formula);

    if (rpn.data == NULL) {
        printf("Ошибка составления RPN\n");
        free(formula);
        return 1;
    }

    char variables[26] = {0};
    size_t var_count = find_variables(formula, variables);

    TruthTable table = {variables, var_count, 0, NULL};

    if (build_truth_table(
        &rpn,
        variables,
        var_count,
        &table
    )) {
        free(table.results);
        free(rpn.data);
        free(formula);
        return 1;
    }

    print_truth_table(&table, formula);

    if (var_count == 0) {
        printf("Формула не содержит переменные, невозможно построить СДНФ и СКНФ.\n\n");
        printf("Фиктивных переменных нет.\n\n");

        printf("Вывод через базис {&, |, !}:\n");
        if (table.results[0] == 0) {
            printf(GREEN "X" RESET " & " RED "!X" RESET"\n");
        } else {
            printf(GREEN "X" RESET " | " RED "!X" RESET"\n");
        }

        printf("Вывод через базис {#}:\n");
        if (table.results[0] == 0) {
            printf(BLUE"X"RESET" # ("BLUE"X"RESET" # "BLUE"X"RESET")\n");
        } else {
            printf("("BLUE"X"RESET" # ("BLUE"X"RESET" # "BLUE"X"RESET")) # "
                "("BLUE"X"RESET" # ("BLUE"X"RESET" # "BLUE"X"RESET"))\n");
        }

        printf("Вывод через базис {/}:\n");
        if (table.results[0] == 0) {
            printf("("BLUE"X"RESET" / ("BLUE"X"RESET" / "BLUE"X"RESET")) / "
                "("BLUE"X"RESET" / ("BLUE"X"RESET" / "BLUE"X"RESET"))\n");
        } else {
            printf(BLUE"X"RESET" / ("BLUE"X"RESET" / "BLUE"X"RESET")\n");
        }

        printf("Вывод через базис {^, &, 1}:\n");
        if (table.results[0] == 0) {
            printf(BLUE"1"RESET" ^ "BLUE "1"RESET"\n");
        } else {
            printf(BLUE"1"RESET"\n");
        }

    } else {
        print_sdnf(&table);
        print_sknf(&table);

        int fictititons_variables[26] = {0};
        size_t last_fictitious_variable = find_fictitious_variables(&table, fictititons_variables);

        if (last_fictitious_variable) {
            print_fictitious_variables(
                &table,
                fictititons_variables,
                last_fictitious_variable
            );
        } else {
            printf("Фиктивных переменных нет.\n\n");
        }

        Imps prime_imps = {0};

        if (find_simple_implicants(&table, &prime_imps)) {
            free(table.results);
            free(rpn.data);
            free(formula);
            return 1;
        }

        print_dnf(&prime_imps, variables, var_count);

        print_nor(&prime_imps, variables, var_count);

        print_nand(&prime_imps, variables, var_count);

        if (print_zhegalkin(table.results, variables, var_count)) {
            free(prime_imps.implicants);
            free(table.results);
            free(rpn.data);
            free(formula);
            return 1;
        }

        free(prime_imps.implicants);
    }

    free(table.results);
    free(rpn.data);
    free(formula);
    return 0;
}
