// 007ab191 FUN_007ab191 [[007ab191, 007ab30d]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_007ab191(int *param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  undefined4 uVar3;
  float10 fVar4;
  undefined1 auStack_84 [64];
  undefined1 auStack_44 [64];
  
  FUN_00469c37();
  FUN_00469c37();
  iVar1 = param_1[0x13];
  iVar2 = param_1[9];
  if (iVar1 != 0) {
    FUN_0091cb47();
    if (*(char *)(iVar2 + 0x388) != '\0') {
      param_1[0x6d] = param_1[0x97];
    }
    FUN_00659357(iVar2,1,param_2);
    FUN_0047539b();
    fVar4 = (float10)FUN_00406680(((*(float *)(iVar2 + 0x34c) * (float)param_1[0x67] +
                                   *(float *)(iVar2 + 0x344)) * *(float *)(iVar2 + 0x374)) /
                                  (*(float *)(iVar2 + 0x370) + *(float *)(iVar2 + 0x374)) -
                                  *(float *)(iVar2 + 0x378),_DAT_00dcade8,_DAT_00dcadf8);
    FUN_007ab346((float)fVar4);
    uVar3 = FUN_00780478();
    FUN_008500ca(auStack_44,uVar3);
    (**(code **)(*param_1 + 0xe8))(auStack_84);
    uVar3 = (**(code **)(*param_1 + 0x78))();
    FUN_00478dfc(uVar3);
    *(undefined4 *)(iVar1 + 0x298) = 0;
    *(undefined4 *)(iVar1 + 0x29c) = 0;
    *(undefined4 *)(iVar1 + 0x2a0) = 0;
    FUN_0047539b();
    fVar4 = (float10)FUN_00406680(*(float *)(iVar2 + 0x34c) * (float)param_1[0x67] +
                                  *(float *)(iVar2 + 0x344),_DAT_00dcade8,_DAT_00dcadf8);
    FUN_007ab346((float)fVar4);
    uVar3 = FUN_00780478();
    FUN_008500ca(auStack_44,uVar3);
    (**(code **)(*param_1 + 0xe8))(auStack_84);
  }
  return;
}


