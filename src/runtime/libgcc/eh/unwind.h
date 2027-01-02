/* EE DWARF unwinding in SLUS_201.51, 0x319638..0x31A0FF. The frame and
 * exception records come from the public GCC 2.95.2 headers. The retail
 * split between throw_helper and its two callers differs from libgcc2.c.
 * Keep these functions in the context TU for its private get_eh_context. */
#ifndef KL2_LIBGCC_EH_UNWIND_H
#define KL2_LIBGCC_EH_UNWIND_H

#include <gcc/frame.h>

short __get_eh_table_version(exception_descriptor *descriptor) {
    return descriptor->lang.version;
}

short __get_eh_table_language(exception_descriptor *descriptor) {
    return descriptor->lang.language;
}

/* The older table has a 12-byte stride (0x31966C). For overlapping
 * regions the innermost entry wins, including the last of equal ranges. */
static void *old_find_exception_handler(void *pc, old_exception_table *entries) {
    int index;
    int selected = -1;

    if (entries) {
        for (index = 0; entries[index].start_region != (void *)-1; index++) {
            if (entries[index].start_region <= pc && pc < entries[index].end_region) {
                if (selected == -1 || (entries[index].end_region <= entries[selected].end_region &&
                                       entries[index].start_region >= entries[selected].start_region)) {
                    selected = index;
                }
            } else if (selected >= 0 && entries[index].start_region > pc) {
                break;
            }
        }
        if (selected != -1) {
            return entries[selected].exception_handler;
        }
    }
    return 0;
}

/* The 16-byte records at descriptor + 8 have a matcher argument.
 * 0x319770 resumes at the entry following the one used for rethrow. */
static void *find_exception_handler(void *pc, exception_descriptor *descriptor,
                                    __eh_info *info, int resume, int *cleanup) {
    int index;
    exception_table *entries;
    void *handler = 0;

    *cleanup = 1;
    if (descriptor) {
        index = 0;
        entries = descriptor->table;
        if (resume) {
            exception_table *previous = pc;

            index = previous - entries;
            pc = previous->end_region - 1;
            if (entries[index].start_region != (void *)-1) {
                index++;
            }
        } else {
            pc--;
        }
        for (; entries[index].start_region != (void *)-1; index++) {
            if (entries[index].start_region <= pc && pc < entries[index].end_region) {
                if (entries[index].match_info) {
                    __eh_matcher match = info->match_function;

                    if (match && match(info, entries[index].match_info, descriptor)) {
                        if (!handler) {
                            handler = entries[index].exception_handler;
                        }
                        *cleanup = 0;
                        break;
                    }
                } else if (!handler) {
                    handler = entries[index].exception_handler;
                }
            }
        }
    }
    return handler;
}

/* This is the GCC register-window hook. EE registers do not rotate
 * on a call. The return-column check before this hook is still visible
 * at 0x319CEC..0x319CF8, with no further register copy on this target. */
static inline int inRegisterWindow(unsigned int reg, frame_state *frame) {
    return 0;
}

static long *get_reg_addr(unsigned int reg, frame_state *frame, frame_state *inner) {
    while (frame->saved[reg] == REG_SAVED_REG) {
        reg = frame->reg_or_offset[reg];
        if (inRegisterWindow(reg, frame)) {
            frame = inner;
            inner = 0;
        }
    }
    if (frame->saved[reg] == REG_SAVED_OFFSET) {
        return frame->cfa + frame->reg_or_offset[reg];
    }
    abort();
}

static void copy_reg(unsigned int reg, frame_state *source, frame_state *destination) {
    long *from = get_reg_addr(reg, source, 0);
    long *to = get_reg_addr(reg, destination, 0);

    memcpy(to, from, __builtin_dwarf_reg_size(reg));
}

/* At 0x319B90 the unwinder reads a 64-bit long and sign-extends the
 * low 32 bits to recover the EE address. */
static inline void *savedAddress(unsigned int reg, frame_state *frame, frame_state *inner) {
    return (void *)(int)*get_reg_addr(reg, frame, inner);
}

static frame_state *next_stack_level(void *pc, frame_state *frame, frame_state *outer) {
    outer = __frame_state_for(pc, outer);
    if (!outer) {
        return 0;
    }
    if (frame->saved[outer->cfa_reg]) {
        outer->cfa = savedAddress(outer->cfa_reg, frame, 0);
    } else {
        outer->cfa = frame->cfa;
    }
    outer->cfa += outer->cfa_offset;
    return outer;
}

void __unwinding_cleanup(void) {
}

static void *throw_helper(struct eh_context *context, void *pc, frame_state *initial, frame_state **cursor) {
    frame_state *frame = *cursor;
    frame_state scratch;
    frame_state *other = &scratch;
    void *origin = pc;
    void *handler;
    void *firstHandler;
    void *firstPc;
    frame_state firstFrame;
    int typed;
    int cleanup = 0;
    int onlyCleanup = 0;
    int resume = 0;
    int haveCleanup = 0;
    __eh_info *info = context->info;

    /* 0x319A5C reads the first frame through the fourth argument.
     * Swap frame buffers at every step. Keep the first cleanup while
     * searching for a typed handler farther up the stack. */
    if (context->table_index) {
        resume = 1;
    }
    handler = 0;
    for (;;) {
        frame_state *previous = frame;

        frame = next_stack_level(pc, frame, other);
        other = previous;
        if (!frame) {
            break;
        }
        if (!frame->eh_ptr) {
            typed = 0;
        } else {
            typed = ((exception_descriptor *)frame->eh_ptr)->runtime_id_field == NEW_EH_RUNTIME;
        }
        if (resume) {
            resume = 0;
            handler = find_exception_handler(context->table_index, frame->eh_ptr, info, 1, &cleanup);
            context->table_index = 0;
        } else if (typed) {
            handler = find_exception_handler(pc, frame->eh_ptr, info, 0, &cleanup);
        } else {
            handler = old_find_exception_handler(pc, frame->eh_ptr);
        }
        if (handler) {
            if (cleanup) {
                if (!haveCleanup) {
                    firstFrame = *frame;
                    firstHandler = handler;
                    firstPc = pc;
                    haveCleanup = 1;
                    onlyCleanup = 1;
                }
            } else {
                onlyCleanup = 0;
                break;
            }
        }
        pc = savedAddress(frame->retaddr_column, frame, other) - 1;
    }
    if (haveCleanup) {
        frame = &firstFrame;
        handler = firstHandler;
        pc = firstPc;
        if (onlyCleanup) {
            __unwinding_cleanup();
        }
    }
    if (!handler) {
        __terminate();
    }
    context->handler_label = handler;
    if (pc == origin) {
        frame = initial;
    } else {
        int reg;
        void *target = pc;

        /* Replay the walk up to the selected PC to restore the saved
         * registers for the interrupted call chain (0x319C0C). */
        pc = origin;
        *frame = *initial;
        while (pc != target) {
            frame_state *previous = frame;

            frame = next_stack_level(pc, frame, other);
            other = previous;
            for (reg = 0; reg < FIRST_PSEUDO_REGISTER; reg++) {
                if (reg != frame->retaddr_column && frame->saved[reg]) {
                    copy_reg(reg, frame, initial);
                }
            }
            pc = savedAddress(frame->retaddr_column, frame, other) - 1;
        }
        if (frame->saved[frame->retaddr_column] == REG_SAVED_REG) {
            reg = frame->reg_or_offset[frame->retaddr_column];
            if (inRegisterWindow(reg, frame)) {
                copy_reg(reg, frame, initial);
            }
        }
    }
    /* Retail returns this cursor at 0x319D08. It may point to a local
     * frame. Both EE callers consume its CFA immediately, before any
     * further call. This lifetime assumption is target-specific. */
    *cursor = frame;
    return handler;
}

/* Both entry points need a label in their own frame. They take a
 * 0x2F0-byte snapshot and compute the CFA delta after throw_helper,
 * at 0x319E9C and 0x31A084. The compiler emits the EH return stub. */
void __throw(void) {
    struct eh_context *context = get_eh_context();
    void *pc;
    void *handler;
    frame_state current;
    frame_state *frame = &current;
    frame_state saved;
    frame_state *initial = &saved;

    if (!context->info) {
        __terminate();
    }
unwind:
    frame = __frame_state_for(&&unwind, frame);
    if (!frame) {
        __terminate();
    }
    frame->cfa = __builtin_dwarf_cfa();
    *initial = *frame;
    __builtin_unwind_init();
    pc = __builtin_extract_return_addr(__builtin_return_address(0)) - 1;
    handler = throw_helper(context, pc, initial, &frame);
    __builtin_eh_return(context, frame->cfa - initial->cfa, handler);
}

void __rethrow(void *index) {
    struct eh_context *context = get_eh_context();
    void *pc;
    void *handler;
    frame_state current;
    frame_state *frame = &current;
    frame_state saved;
    frame_state *initial = &saved;

    if (!context->info) {
        __terminate();
    }
    context->table_index = index;
unwind:
    frame = __frame_state_for(&&unwind, frame);
    if (!frame) {
        __terminate();
    }
    frame->cfa = __builtin_dwarf_cfa();
    *initial = *frame;
    __builtin_unwind_init();
    pc = __builtin_extract_return_addr(__builtin_return_address(0)) - 1;
    handler = throw_helper(context, pc, initial, &frame);
    __builtin_eh_return(context, frame->cfa - initial->cfa, handler);
}

#endif
