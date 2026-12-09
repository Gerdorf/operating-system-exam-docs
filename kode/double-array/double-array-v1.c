#include <stdio.h>

#define N 1000

int main(void)
{

    int a[N][N];
    int c = 0;
    int i, j;

    for (i = 0; i < N; i++){
        for (j = 0; j < N; j++) 
            printf("a[%d][%d] = %p\n", i, j, (void *)&a[i][j]);
        getchar();
    }

    return 0;
}