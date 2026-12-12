// 007d562d FUN_007d562d [[007d562d, 007d5659]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_007d562d(int param_1)

{
  undefined4 uVar1;
  undefined4 uVar2;
  
  if (*_DAT_0112e694 == 1) {
    uVar2 = 0;
    *(undefined4 *)(param_1 + 0x68) = *(undefined4 *)(param_1 + 100);
    uVar1 = 0x800;
  }
  else {
    *(undefined4 *)(param_1 + 0x68) = 0;
    uVar2 = 0x800;
    uVar1 = 0;
  }
  (**(code **)(**(int **)(param_1 + 0x10) + 0x54))(uVar1,uVar2);
  return;
}


