/* SLUS_201.51, 0x1000C8 and 0x100100. The constructor passes a
 * null-terminated table of five .eh_frame series and a six-word
 * registration object. The destructor passes the same table. */
struct object;
extern void *D_331900[6];
extern struct object D_3FCA48;

extern void __register_frame_info_table(void *table, struct object *ob);
extern void *__deregister_frame_info(void *table);

void reg_frame(void) {
    __register_frame_info_table(D_331900, &D_3FCA48);
}

void dereg_frame(void) {
    __deregister_frame_info(D_331900);
}
