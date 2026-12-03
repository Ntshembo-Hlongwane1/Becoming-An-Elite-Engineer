// A small buggy program (built WITH the link-in detector): a heap overflow + a leak.
#include <cstring>
int main() {
    char* p = new char[16];
    for (int i = 0; i < 20; ++i) p[i] = 'A';   // overflow: writes 4 bytes past the 16-byte block
    delete[] p;                                 // detector's canary check fires here
    char* leaked = new char[48]; (void)leaked;  // never deleted -> reported as a leak at exit
    return 0;
}
