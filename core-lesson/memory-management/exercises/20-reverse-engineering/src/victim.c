/* Exercise 20 — the program you will reverse. Your own code; you'll read it as a stripped binary.
   A classic stack buffer overflow (Lesson 5 frame + Lesson 19 control-flow hijack). */
#include <stdio.h>
#include <string.h>

static void greet(const char* name) {   /* a frame with a fixed 16-byte local buffer */
    char buf[16];
    strcpy(buf, name);                   /* NO bounds check -> stack buffer overflow (the bug) */
    printf("hello, %s\n", buf);
}
int main(int argc, char** argv) {
    if (argc > 1) greet(argv[1]);
    else puts("usage: victim <name>");
    return 0;
}
