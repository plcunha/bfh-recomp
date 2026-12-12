// 00831671 FUN_00831671 [[00831671, 008316c0]]

void __thiscall FUN_00831671(int param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  uint uStack_4;
  
  uStack_4 = DAT_01135bd0 ^ (uint)&uStack_4;
  iVar1 = param_1 + 0x18;
  if (*(char *)(param_1 + 0x34) == '\0') {
    iVar1 = param_1 + 0x38;
  }
  iVar1 = Ordinal_20(*(undefined4 *)(param_1 + 0x14),param_2,param_3,0,iVar1,0x10);
  if (iVar1 == -1) {
    FUN_00830fd6();
  }
  *(int *)(param_1 + 0x5c) = *(int *)(param_1 + 0x5c) + 1;
  FUN_008adf18();
  return;
}


