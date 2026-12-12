// 008312ac FUN_008312ac [[008312ac, 00831340]]

void __thiscall FUN_008312ac(int param_1,undefined4 param_2)

{
  undefined2 uVar1;
  int iVar2;
  uint uStack_1c;
  undefined4 uStack_18;
  undefined4 uStack_14;
  undefined4 uStack_10;
  undefined4 uStack_c;
  uint uStack_8;
  
  uStack_8 = DAT_01135bd0 ^ (uint)&stack0xfffffffc;
  *(bool *)(param_1 + 0x34) = (short)param_2 != 0;
  uStack_1c = (uint)((short)param_2 != 0);
  iVar2 = Ordinal_21(*(undefined4 *)(param_1 + 0x14),0xffff,0x20,&uStack_1c,1);
  if (iVar2 == 0) {
    if (*(char *)(param_1 + 0x34) != '\0') {
      uStack_18 = 0;
      uStack_14 = 0;
      uStack_10 = 0;
      uStack_c = 0;
      uStack_14 = Ordinal_8(0xffffffff);
      uStack_18 = CONCAT22(uStack_18._2_2_,2);
      uVar1 = Ordinal_9(param_2);
      uStack_18 = CONCAT22(uVar1,(undefined2)uStack_18);
      *(undefined4 *)(param_1 + 0x18) = uStack_18;
      *(undefined4 *)(param_1 + 0x1c) = uStack_14;
      *(undefined4 *)(param_1 + 0x20) = uStack_10;
      *(undefined4 *)(param_1 + 0x24) = uStack_c;
    }
  }
  else {
    *(undefined1 *)(param_1 + 0x34) = 0;
  }
  FUN_008adf18();
  return;
}


