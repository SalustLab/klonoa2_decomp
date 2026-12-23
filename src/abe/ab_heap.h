#ifndef AB_HEAP_H
#define AB_HEAP_H

extern "C" {
#include "okanoyo/okio.h"
}

class Heap {
public:
    template<class T> static void Delete(T *ptr) {
        freemem(ptr);
    }
};

template<class T> void abEraseObjwork(T *objw);

#endif
