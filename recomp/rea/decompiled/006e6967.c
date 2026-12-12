// 006e6967 FUN_006e6967 [[006e6967, 006e69a2]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __fastcall FUN_006e6967(int param_1)

{
  int iVar1;
  int iVar2;
  
  iVar2 = *(int *)(param_1 + 0x1d4);
  if (iVar2 == 0) {
    iVar2 = 0;
  }
  else {
    iVar2 = *(int *)(iVar2 + 4);
  }
  if (iVar2 != 0) {
    iVar2 = *(int *)(param_1 + 0x1d4);
    if (iVar2 == 0) {
      iVar2 = 0;
    }
    else {
      iVar2 = *(int *)(iVar2 + 4);
    }
    iVar1 = (**(code **)(*_DAT_011fd0b4 + 0x30))();
    if (iVar2 == iVar1) {
      return 1;
    }
  }
  return 0;
}


