// 006ed8a6 FUN_006ed8a6 [[006ed8a6, 006ed8fc]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __fastcall FUN_006ed8a6(int param_1)

{
  char cVar1;
  int iVar2;
  
  if (((*(int *)(param_1 + 0x14) != 0) &&
      (iVar2 = (**(code **)(**(int **)(param_1 + 0x14) + 0xdc))(), 0 < iVar2)) &&
     (iVar2 = (**(code **)(**(int **)(param_1 + 0x14) + 0xdc))(), iVar2 < 4)) {
    return 0;
  }
  if (((*(int *)(param_1 + 0x1c) != 0) &&
      (cVar1 = (**(code **)(*_DAT_0116f628 + 0x158))(), cVar1 == '\0')) &&
     (cVar1 = (**(code **)(**(int **)(param_1 + 0x1c) + 0xd4))(), cVar1 == '\0')) {
    return 0;
  }
  return 1;
}


