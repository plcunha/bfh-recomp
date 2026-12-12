// 0055837a FUN_0055837a [[0055837a, 005583d8]]

undefined4 * __fastcall FUN_0055837a(int param_1)

{
  undefined4 uVar1;
  int iVar2;
  undefined4 *puVar3;
  
  if (*(int *)(param_1 + 0x20) == 0) {
    *(undefined1 *)(param_1 + 0xa0) = 1;
    iVar2 = FUN_0092ae43();
    puVar3 = (undefined4 *)(param_1 + 0xa4);
    *puVar3 = *(undefined4 *)(iVar2 + 0x354);
  }
  else {
    if (*(int *)(param_1 + 0x20) == 1) {
      uVar1 = **(undefined4 **)(param_1 + 0x24);
      *(undefined1 *)(param_1 + 0xa0) = 0;
      iVar2 = FUN_0092ae43();
      *(undefined4 *)(iVar2 + 0x354) = uVar1;
    }
    puVar3 = (undefined4 *)0x0;
  }
  return puVar3;
}


