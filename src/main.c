#include <stdio.h>
#include <string.h>

#define BDAG_VERSION "0.1.0"

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        (void)printf("BitcoinDAG AI node scaffold v%s\n", BDAG_VERSION);
        return 0;
    }

    (void)printf("BitcoinDAG AI (BDAG) — development scaffold\n");
    (void)printf("No networking, mining, wallet, or consensus is implemented yet.\n");
    return 0;
}
