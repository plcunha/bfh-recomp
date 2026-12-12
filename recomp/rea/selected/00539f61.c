// 00539f61 FUN_00539f61 [[00539f61, 00539fcb]]

undefined4 * __fastcall FUN_00539f61(int param_1)

{
  undefined4 uVar1;
  int iVar2;
  undefined4 *puVar3;
  
  if (*(int *)(param_1 + 0x20) == 0) {
    *(undefined1 *)(param_1 + 0xa0) = 1;
    iVar2 = FUN_0091cc73();
    puVar3 = (undefined4 *)(param_1 + 0xa4);
    *puVar3 = *(undefined4 *)(iVar2 + 0xb0);
  }
  else {
    if (*(int *)(param_1 + 0x20) == 1) {
      uVar1 = **(undefined4 **)(param_1 + 0x24);
      *(undefined1 *)(param_1 + 0xa0) = 0;
      iVar2 = FUN_0091cc73();
      *(undefined4 *)(iVar2 + 0xb0) = uVar1;
    }
    puVar3 = (undefined4 *)0x0;
  }
  return puVar3;
}


