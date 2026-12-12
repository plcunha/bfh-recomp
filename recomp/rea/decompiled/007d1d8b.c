// 007d1d8b FUN_007d1d8b [[007d1d8b, 007d1df4]]

void __fastcall FUN_007d1d8b(int *param_1)

{
  int iVar1;
  undefined4 uVar2;
  
  if (param_1[0x50] != 0) {
    iVar1 = (**(code **)(*param_1 + 0x34))();
    FUN_004128d2(iVar1 + 0x30);
    uVar2 = FUN_00488a7e(iVar1);
    FUN_007313b5(uVar2);
    param_1[0x52] = param_1[0x52] + 1;
    if (param_1[0x52] == 0x10) {
      param_1[0x52] = 0;
    }
  }
  return;
}


