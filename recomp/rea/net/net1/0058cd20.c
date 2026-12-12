// 0058cd20 FUN_0058cd20 [[0058cd20, 0058cd9c]]

void __fastcall FUN_0058cd20(int param_1)

{
  int *piVar1;
  int *piVar2;
  char cVar3;
  int iVar4;
  undefined4 *puVar5;
  undefined4 auStack_24 [4];
  undefined1 uStack_14;
  undefined4 uStack_10;
  undefined4 uStack_c;
  uint uStack_8;
  
  uStack_8 = DAT_01135bd0 ^ (uint)&stack0xfffffffc;
  piVar1 = *(int **)(param_1 + 0x10);
  piVar2 = (int *)*piVar1;
  while (piVar2 != piVar1) {
    puVar5 = auStack_24;
    for (iVar4 = 7; iVar4 != 0; iVar4 = iVar4 + -1) {
      *puVar5 = 0;
      puVar5 = puVar5 + 1;
    }
    uStack_14 = 0x10;
    uStack_c = 0;
    uStack_10 = 0;
    iVar4 = FUN_00831948(0);
    if ((iVar4 == 0) && (cVar3 = FUN_00831375(), cVar3 != '\0')) break;
    FUN_0058e1a2();
    piVar1 = *(int **)(param_1 + 0x10);
  }
  FUN_008adf18();
  return;
}


