/* Clean-room reconstruction from SLUS_201.51. The startup code at 0x001000AC
 * passes main's result to Exit. The alternate entry at 0x001000B8 passes zero. */
extern void Exit(int status);

void _exit(int status) {
    Exit(0);
}
