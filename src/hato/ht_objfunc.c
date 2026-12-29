#include "hato.h"

extern void htBoss02(OBJWORK *objw);
extern void htBoss02Bunsin(OBJWORK *objw);
extern void htBoss03(OBJWORK *objw);
extern void htBoss06(OBJWORK *objw);
extern void htBoss06MistBall(OBJWORK *objw);
extern void htB2_Eff(OBJWORK *objw);
extern void htBoss_Gimm(OBJWORK *objw);
extern void func_001388F0(OBJWORK *objw);
extern void htAttackTop(OBJWORK *objw);
extern void htBoss04(OBJWORK *objw);
extern void htBoostRing(OBJWORK *objw);
extern void htAttackNut(OBJWORK *objw);
extern void htBMyu(OBJWORK *objw);
extern void htBMyuPa(OBJWORK *objw);
extern void htAttackIce(OBJWORK *objw);
extern void htBoss07(OBJWORK *objw);
extern void htB7Bit(OBJWORK *objw);
extern void htZakoBalloon(OBJWORK *objw);
extern void htBoss08(OBJWORK *objw);
extern void htItem(OBJWORK *objw);
extern void htZTat(OBJWORK *objw);
extern void htZTat2(OBJWORK *objw);
extern void htZTat2Pa(OBJWORK *objw);
extern void htSound(OBJWORK *objw);
extern void htZObake(OBJWORK *objw);
extern void htTakaEffect(OBJWORK *objw);
extern void htBoss71BG(OBJWORK *objw);
extern void htNemo(OBJWORK *objw);
extern void htB7Bit2(OBJWORK *objw);
extern void htB7BitPa(OBJWORK *objw);
extern void htBG71Obj(OBJWORK *objw);
extern void htPtBoss(OBJWORK *objw);
extern void func_0015FE48(OBJWORK *objw);
extern void htBoostRing1702(OBJWORK *objw);
extern void htBoss00(OBJWORK *objw);
extern void htBoss00Hand(OBJWORK *objw);
extern void htZTat2Bomb(OBJWORK *objw);
extern void htEvJora(OBJWORK *objw);
extern void htArea2702(OBJWORK *objw);
extern void htKingAttack(OBJWORK *objw);

static void htBossNull(OBJWORK *objw) {
}

static void (*htObjJTbl[])(OBJWORK *) = {
    htBossNull,
    htBoss02,
    htBoss02Bunsin,
    htBoss03,
    htBoss06,
    htBoss06MistBall,
    htB2_Eff,
    htBoss_Gimm,
    func_001388F0,
    htAttackTop,
    htBoss04,
    htBoostRing,
    htAttackNut,
    htBMyu,
    htBMyuPa,
    htAttackIce,
    htBoss07,
    htB7Bit,
    htZakoBalloon,
    htBoss08,
    htItem,
    htZTat,
    htZTat2,
    htZTat2Pa,
    htSound,
    htZObake,
    htTakaEffect,
    htBoss71BG,
    htNemo,
    htB7Bit2,
    htB7BitPa,
    htBG71Obj,
    htPtBoss,
    func_0015FE48,
    htBoostRing1702,
    htBoss00,
    htBoss00Hand,
    htZTat2Bomb,
    htBossNull,
    htEvJora,
    htEvJora,
    htArea2702,
    htKingAttack,
    NULL
};

void htObjFunc(OBJWORK *objw) {
    htObjJTbl[objw->stat1](objw);
}
