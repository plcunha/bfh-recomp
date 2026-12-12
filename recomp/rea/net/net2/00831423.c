// 00831423 FUN_00831423 [[00831423, 0083147e]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 * __fastcall FUN_00831423(undefined4 *param_1)

{
  undefined4 uVar1;
  int iVar2;
  undefined4 *puVar3;
  
  uVar1 = _DAT_00d2b0dc;
  param_1[5] = 0xffffffff;
  param_1[1] = 0;
  param_1[2] = 0;
  param_1[4] = 0;
  *param_1 = FUN_00e6e060;
  puVar3 = param_1 + 6;
  for (iVar2 = 7; iVar2 != 0; iVar2 = iVar2 + -1) {
    *puVar3 = 0;
    puVar3 = puVar3 + 1;
  }
  param_1[0xc] = 0;
  param_1[0xb] = 0;
  *(undefined1 *)(param_1 + 10) = 0x10;
  puVar3 = param_1 + 0xe;
  for (iVar2 = 7; iVar2 != 0; iVar2 = iVar2 + -1) {
    *puVar3 = 0;
    puVar3 = puVar3 + 1;
  }
  param_1[0x14] = 0;
  param_1[0x13] = 0;
  *(undefined1 *)(param_1 + 0x12) = 0x10;
  param_1[0x16] = uVar1;
  *(undefined1 *)(param_1 + 0x15) = 0;
  param_1[0x17] = 0;
  *(undefined1 *)(param_1 + 0xd) = 0;
  return param_1;
}


