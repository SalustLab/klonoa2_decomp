#include "abe/ab_heap.h"
#include "abe/ab_packet.h"

extern "C" {
#include "nakano/main.h"
}

extern "C" void abObjFunc(OBJWORK *objw);
extern "C" void abAlphaFill(int alpha);
extern "C" void func_0024C3C8();

class CObjectContainer {
public:
    enum { Capacity = 32 };
    OBJWORK *objects;

    OBJWORK *begin() { return objects; }
    OBJWORK *end() { return objects + Capacity; }
};

class CDistortionContainer : public CObjectContainer {
};

extern "C" OBJWORK *func_0024D008(CObjectContainer *container) {
    for (OBJWORK *objw = container->begin(); objw < container->end(); ++objw) {
        if (!objw->stat0) {
            return objw;
        }
    }
    return NULL;
}

class ObjectBuffer {
    s32 size;
    OBJWORK *objects;

public:
    ObjectBuffer(s32 size) : size(size), objects(NULL) {}
    OBJWORK *Allocate() {
        objects = (OBJWORK *)getBuff(1, size, NULL, NULL);
        return objects;
    }
};

extern "C" void func_0024D048(CObjectContainer *container) {
    ObjectBuffer buffer(CObjectContainer::Capacity * sizeof(OBJWORK));
    container->objects = buffer.Allocate();
    for (OBJWORK *objw = container->begin(); objw < container->end(); ++objw) {
        objw->stat0 = 0;
    }
}

extern "C" void func_0024D0C8(CObjectContainer *container, OBJWORK *objw) {
}

extern "C" void func_0024D0D0(CObjectContainer *container, OBJWORK *objw) {
    for (OBJWORK *child = container->begin(); child < container->end(); ++child) {
        if (child->stat0) {
            abObjFunc(child);
        }
    }
}

extern "C" void func_0024D140(CObjectContainer *container, OBJWORK *objw) {
}

extern "C" void func_0024D148(CObjectContainer *container, OBJWORK *objw) {
    for (OBJWORK *child = container->begin(); child < container->end(); ++child) {
        if (child->stat0 && child->draw) {
            child->draw(child);
        }
    }
}

extern "C" void func_0024D1C0(CObjectContainer *container, OBJWORK *objw) {
    for (OBJWORK *child = container->begin(); child < container->end(); ++child) {
        if (child->stat0 && child->drmir) {
            child->drmir(child);
        }
    }
}

extern "C" void func_0024D238(CObjectContainer *container, OBJWORK *objw) {
    for (OBJWORK *child = container->begin(); child < container->end(); ++child) {
        if (child->stat0 && child->dreff) {
            child->dreff(child);
        }
    }
}

extern "C" void func_0024D2B0(CObjectContainer *container, OBJWORK *objw) {
    for (OBJWORK *child = container->begin(); child < container->end(); ++child) {
        if (child->stat0 && child->drmiref) {
            child->drmiref(child);
        }
    }
}

extern "C" void func_0024D328() {
}

extern "C" void thunk_FUN_0024d048(CDistortionContainer *container) {
    func_0024D048(container);
}

extern "C" void func_0024D338(CDistortionContainer *container, OBJWORK *objw) {
    OBJWORK *child;
    for (child = container->begin(); child < container->end(); ++child) {
        if (child->stat0) {
            break;
        }
    }
    if (child != container->end()) {
        abAlphaFill(0);
        func_0024D238(container, NULL);
        func_0024C3C8();
    }
}

extern "C" void func_0024D3B0(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_0024D450(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}
