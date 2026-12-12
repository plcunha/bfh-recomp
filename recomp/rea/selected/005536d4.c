// 005536d4 FUN_005536d4 [[005536d4, 00553738]]

undefined4 * __fastcall FUN_005536d4(int param_1)

{
  undefined4 uVar1;
  int iVar2;
  undefined4 *puVar3;
  
  if (*(int *)(param_1 + 0x20) == 0) {
    *(undefined1 *)(param_1 + 0xa0) = 1;
    iVar2 = FUN_0091cc73();
    puVar3 = (undefined4 *)(param_1 + 0xa4);
    *puVar3 = *(undefined4 *)(iVar2 + 0xc);
  }
  else {
    if (*(int *)(param_1 + 0x20) == 1) {
      uVar1 = **(undefined4 **)(param_1 + 0x24);
      *(undefined1 *)(param_1 + 0xa0) = 0;
      iVar2 = FUN_0091cc73();
      *(undefined4 *)(iVar2 + 0xc) = uVar1;
    }
    puVar3 = (undefined4 *)0x0;
  }
  return puVar3;
}


