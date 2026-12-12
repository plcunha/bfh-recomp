// 0058da6f FUN_0058da6f [[0058da6f, 0058daf4]]

void __thiscall FUN_0058da6f(int param_1,undefined4 param_2,undefined4 param_3)

{
  char cVar1;
  undefined4 *puVar2;
  int iVar3;
  undefined4 uStack_2c;
  undefined4 uStack_28;
  undefined4 auStack_24 [4];
  undefined1 uStack_14;
  undefined4 uStack_10;
  undefined4 uStack_c;
  uint uStack_8;
  
  uStack_8 = DAT_01135bd0 ^ (uint)&stack0xfffffffc;
  uStack_28 = param_3;
  puVar2 = auStack_24;
  for (iVar3 = 7; iVar3 != 0; iVar3 = iVar3 + -1) {
    *puVar2 = 0;
    puVar2 = puVar2 + 1;
  }
  uStack_14 = 0x10;
  uStack_c = 0;
  uStack_10 = 0;
  iVar3 = FUN_00831948(0);
  if ((iVar3 == 0) && (cVar1 = FUN_0058cbad(uStack_28,&uStack_2c), cVar1 != '\0')) {
    puVar2 = (undefined4 *)FUN_0058ec2f(param_2);
    *puVar2 = uStack_2c;
    puVar2[1] = uStack_28;
    *(undefined4 *)(param_1 + 0x1c) = **(undefined4 **)(param_1 + 0x10);
  }
  FUN_008adf18();
  return;
}


