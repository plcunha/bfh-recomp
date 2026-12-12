// 0092c0c2 FUN_0092c0c2 [[0092c0c2, 0092c0f9]]

undefined4 __fastcall FUN_0092c0c2(int param_1)

{
  int iVar1;
  undefined4 uVar2;
  
  if (*(int *)(param_1 + 0x15c) == 0) {
    iVar1 = FUN_0040329c(0x3c);
    if (iVar1 == 0) {
      uVar2 = 0;
    }
    else {
      uVar2 = FUN_00705121();
    }
    *(undefined4 *)(param_1 + 0x15c) = uVar2;
    FUN_0092bc57();
  }
  return *(undefined4 *)(param_1 + 0x15c);
}


