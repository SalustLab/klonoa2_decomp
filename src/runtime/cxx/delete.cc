/* The destructors at 0x31DB00 and 0x31BDF0 call this only for a deleting
 * destructor. The empty exception specification generates the handler
 * calls to __check_eh_spec at 0x31DAC0 and terminate at 0x31DAE8. */
extern "C" void free(void *);

extern "C" void func_0031DA88(void *ptr) throw() {
    if (ptr) free(ptr);
}
