// 008317d8 FUN_008317d8 [[008317d8, 0083186c]]

void __thiscall FUN_008317d8(int *param_1,undefined4 param_2)

{
  char cVar1;
  int iVar2;
  undefined4 uStack_18;
  undefined4 uStack_14;
  undefined4 uStack_10;
  undefined4 uStack_c;
  uint uStack_8;
  
  uStack_8 = DAT_01135bd0 ^ (uint)&stack0xfffffffc;
  uStack_10 = 0;
  uStack_c = 0;
  uStack_14 = 0;
  uStack_18 = 2;
  param_1[0xe] = 2;
  param_1[0xf] = 0;
  param_1[0x10] = 0;
  param_1[0x11] = 0;
  iVar2 = Ordinal_23(2,2,0x11);
  param_1[5] = iVar2;
  if (iVar2 == -1) {
    Ordinal_111();
  }
  else {
    iVar2 = Ordinal_2(iVar2,&uStack_18,0x10);
    if ((iVar2 == -1) || (cVar1 = (**(code **)(*param_1 + 0x30))(param_2), cVar1 == '\0')) {
      Ordinal_3(param_1[5]);
    }
  }
  FUN_008adf18();
  return;
}


