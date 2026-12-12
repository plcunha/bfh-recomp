// 007d4182 FUN_007d4182 [[007d4182, 007d423e]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_007d4182(int *param_1)

{
  double dVar1;
  undefined1 uVar2;
  int iVar3;
  undefined4 uVar4;
  
  if (param_1[0x46] != 0) {
    iVar3 = (**(code **)(*param_1 + 0x34))();
    FUN_004128d2(iVar3 + 0x30);
    uVar4 = FUN_00488a7e(iVar3);
    FUN_007313b5(uVar4);
    uVar2 = (**(code **)(*(int *)(param_1[4] + 0x19c) + 0x40))();
    *(undefined1 *)(param_1[0x47] * 0x28 + 0x1c + param_1[0x46]) = uVar2;
    iVar3 = FUN_008649c7();
    dVar1 = (double)iVar3;
    if (iVar3 < 0) {
      dVar1 = dVar1 + _DAT_00d2b188;
    }
    *(double *)(param_1[0x47] * 0x28 + 0x20 + param_1[0x46]) = dVar1;
    param_1[0x47] = param_1[0x47] + 1;
    if (param_1[0x47] == 0x10) {
      param_1[0x47] = 0;
    }
  }
  return;
}


