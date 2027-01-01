#include <stdio.h>
int main()
{
	int32_t x = -5;
	int32_t y = x >> 1;
        int64_t z = (int64_t)x;
	printf("x: %i, y: %i, z: %li\n", x, y, z);
	return 0;
}
