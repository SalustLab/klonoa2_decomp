#include "ht_boss02.h"
#include "ht_bcommon.h"
#include "take/object.h"

#define BOSS02(objw) ((htBoss02Data *)(objw)->work)

static void htDelBunsinSub(OBJWORK *objw) {
    EraseSfxObject(BOSS02(objw)->sfx_boss);
    htDeleteObjwork(objw);
}

void htDelBunsin(OBJWORK *objw) {
    if (BOSS02(objw)->flg_bunsin != 0) {
        if (BOSS02(objw)->bunsin[0] != NULL)
            htDelBunsinSub(BOSS02(objw)->bunsin[0]);
        if (BOSS02(objw)->bunsin[1] != NULL)
            htDelBunsinSub(BOSS02(objw)->bunsin[1]);
        if (BOSS02(objw)->bunsin[2] != NULL)
            htDelBunsinSub(BOSS02(objw)->bunsin[2]);

        BOSS02(objw)->flg_bunsin = 0;
        BOSS02(objw)->bunsin[0] = NULL;
        BOSS02(objw)->bunsin[1] = NULL;
        BOSS02(objw)->bunsin[2] = NULL;
    }
}
