// 006a695a FUN_006a695a [[006a695a, 006a6b50]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_006a695a(int *param_1,float param_2)

{
  float *pfVar1;
  undefined4 uVar2;
  int iVar3;
  undefined1 auStack_54 [64];
  undefined1 auStack_14 [12];
  float fStack_8;
  
  if (param_1[0xb3] != 0) {
    FUN_00469c37();
    FUN_0047539b();
    FUN_004128d2(param_1[0xb3] + 0x20);
    (**(code **)(*param_1 + 0x80))(auStack_54);
    param_1[6] = 0;
    if (*(char *)(param_1[0xb3] + 0x1d) != '\0') {
      (**(code **)(*param_1 + 0xb0))();
    }
    FUN_00469c37();
    uVar2 = (**(code **)(*(int *)param_1[0x6a] + 0x298))(0x2f);
    iVar3 = FUN_006a5c33(uVar2);
    FUN_0044e15a(iVar3 + 0x30);
    iVar3 = (**(code **)(*param_1 + 0x78))();
    FUN_004128d2(iVar3 + 0x30);
    FUN_0050e727(auStack_14,auStack_14);
    if (*(char *)(param_1[0xb3] + 0x1d) != '\0') {
      fStack_8 = param_2 * *_DAT_0111e390;
      FUN_004889e5(auStack_14,fStack_8);
    }
    fStack_8 = *_DAT_0111e394 * param_2;
    FUN_004889e5(param_1 + 0xfb,fStack_8);
    if ((*(char *)(param_1[0xb3] + 99) != '\0') && (param_1[0xb4] == 0)) {
      iVar3 = FUN_008649c7();
      param_1[0xb4] = iVar3;
    }
  }
  FUN_00724766(param_2);
  pfVar1 = (float *)(param_1 + 0x112);
  if (0.0 < *pfVar1) {
    *pfVar1 = *pfVar1 - param_2;
  }
  pfVar1 = (float *)(param_1 + 0x113);
  if (0.0 < *pfVar1) {
    *pfVar1 = *pfVar1 - param_2;
  }
  pfVar1 = (float *)(param_1 + 0x114);
  if (0.0 < *pfVar1) {
    *pfVar1 = *pfVar1 - param_2;
  }
  pfVar1 = (float *)(param_1 + 0x115);
  if (0.0 < *pfVar1) {
    *pfVar1 = *pfVar1 - param_2;
  }
  pfVar1 = (float *)(param_1 + 0x116);
  if (0.0 < *pfVar1) {
    *pfVar1 = *pfVar1 - param_2;
  }
  pfVar1 = (float *)(param_1 + 0x117);
  if (0.0 < *pfVar1) {
    *pfVar1 = *pfVar1 - param_2;
  }
  pfVar1 = (float *)(param_1 + 0x118);
  if (0.0 < *pfVar1) {
    *pfVar1 = *pfVar1 - param_2;
  }
  return;
}


