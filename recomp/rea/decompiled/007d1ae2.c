// 007d1ae2 FUN_007d1ae2 [[007d1ae2, 007d1b55]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_007d1ae2(int param_1)

{
  undefined4 *puVar1;
  int iVar2;
  
  if (*_DAT_0112e420 == 1) {
    *(undefined4 *)(param_1 + 0x68) = *(undefined4 *)(param_1 + 100);
    return;
  }
  *(undefined4 *)(param_1 + 0x68) = 0;
  puVar1 = (undefined4 *)(param_1 + 0x188);
  iVar2 = 5;
  do {
    puVar1[-2] = 0;
    puVar1[-1] = 0;
    *puVar1 = 0;
    puVar1 = puVar1 + 3;
    iVar2 = iVar2 + -1;
  } while (iVar2 != 0);
  puVar1 = (undefined4 *)(param_1 + 0x1d4);
  iVar2 = 3;
  do {
    puVar1[-2] = 0;
    puVar1[-1] = 0;
    *puVar1 = 0;
    puVar1 = puVar1 + 3;
    iVar2 = iVar2 + -1;
  } while (iVar2 != 0);
  *(undefined4 *)(param_1 + 0x1c0) = 0;
  *(undefined4 *)(param_1 + 0x1c4) = 0;
  *(undefined4 *)(param_1 + 0x1c8) = 0;
  *(undefined4 *)(param_1 + 0x1f0) = 0;
  *(undefined4 *)(param_1 + 0x174) = 0;
  *(undefined4 *)(param_1 + 0x178) = 0;
  *(undefined4 *)(param_1 + 0x17c) = 0;
  *(undefined4 *)(param_1 + 0x1bc) = 0;
  *(undefined1 *)(param_1 + 0x164) = 0;
  return;
}


