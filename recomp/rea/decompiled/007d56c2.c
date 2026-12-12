// 007d56c2 FUN_007d56c2 [[007d56c2, 007d56ee]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_007d56c2(int param_1)

{
  int iVar1;
  
  if (*_DAT_0112e694 != 1) {
    iVar1 = *(int *)(param_1 + 0x68);
    if (1 < iVar1) {
      *(int *)(param_1 + 0x68) = iVar1 + -1;
      return;
    }
    if (iVar1 == 1) {
      *(undefined4 *)(param_1 + 0x68) = 0;
      (**(code **)(**(int **)(param_1 + 0x10) + 0x54))(0,0x800);
    }
  }
  return;
}


