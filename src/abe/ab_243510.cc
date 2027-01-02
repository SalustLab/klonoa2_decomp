// The only retail access to m_instance is the clear at 0x243514.
struct CObjAnime {
    static void Initialize();
};

static CObjAnime *m_instance = 0;

void CObjAnime::Initialize() {
    m_instance = 0;
}
