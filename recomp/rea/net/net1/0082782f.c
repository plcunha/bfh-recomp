// 0082782f FUN_0082782f [[0082782f, 008278b7]]

void __thiscall FUN_0082782f(int param_1,int param_2)

{
  undefined4 uVar1;
  int iVar2;
  undefined4 *puVar3;
  undefined4 auStack_24 [4];
  undefined1 uStack_14;
  undefined4 uStack_10;
  undefined4 uStack_c;
  uint uStack_8;
  
  uStack_8 = DAT_01135bd0 ^ (uint)&stack0xfffffffc;
  if (param_2 == -1) {
    puVar3 = auStack_24;
    for (iVar2 = 7; iVar2 != 0; iVar2 = iVar2 + -1) {
      *puVar3 = 0;
      puVar3 = puVar3 + 1;
    }
    uStack_14 = 0x10;
    uStack_c = 0;
    uStack_10 = 0;
    iVar2 = FUN_00831948(0);
    if (iVar2 == 0) {
      (**(code **)(**(int **)(param_1 + 0x45c) + 0x20))(auStack_24);
    }
  }
  else {
    iVar2 = FUN_00829860(param_2);
    if (iVar2 != 0) {
      iVar2 = **(int **)(param_1 + 0x45c);
      uVar1 = FUN_00848354();
      (**(code **)(iVar2 + 0x20))(uVar1);
    }
  }
  FUN_008adf18();
  return;
}


