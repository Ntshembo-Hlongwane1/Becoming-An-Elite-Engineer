#include <stdlib.h>
#include <string.h>
int main() { char* p = (char*)malloc(16); strcpy(p, "this is far longer than sixteen bytes"); free(p); return 0; }
