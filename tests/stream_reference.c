#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    srand(12345U);
    for (int i = 0; i < 64; ++i) printf("%d\n", rand() % 256);
    return 0;
}
