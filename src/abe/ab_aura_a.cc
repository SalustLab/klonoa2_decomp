#include "abe/ab_packet.h"

extern "C" {
#include "nakano/main.h"
}

void CGifPacket::SendFromSPAD() {
    m_buf->quad = 0;
    m_buf->word[0] = (m_end - m_buf - 2) | 0x70000000;
    if (m_end - m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)m_buf | 0x80000000));
    }
}

void CGifPacket::Init(void *buf) {
    m_buf = (CData *)buf;
    m_end = m_buf + 2;
    m_giftag1 = m_giftag0 = m_buf + 1;
}
