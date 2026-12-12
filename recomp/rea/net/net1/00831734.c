// 00831734 FUN_00831734 [[00831734, 0083177f]]

void __thiscall FUN_00831734(int param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  undefined4 uStack_c;
  uint uStack_8;
  
  uStack_8 = DAT_01135bd0 ^ (uint)&stack0xfffffffc;
  uStack_c = 0x10;
  iVar1 = Ordinal_17(*(undefined4 *)(param_1 + 0x14),param_2,param_3,0,param_1 + 0x38,&uStack_c);
  if (iVar1 == -1) {
    FUN_00830fd6();
  }
  FUN_008adf18();
  return;
}


