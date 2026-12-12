// 005bb4d7 FUN_005bb4d7 [[005bb4d7, 005bb522]]

undefined4 __fastcall FUN_005bb4d7(int param_1)

{
  undefined4 uVar1;
  undefined4 uVar2;
  
  if (*(int *)(param_1 + 0x20) == 1) {
    uVar1 = **(undefined4 **)(param_1 + 0x24);
    uVar2 = 0;
  }
  else {
    if (*(int *)(param_1 + 0x20) != 2) {
      return 0;
    }
    uVar1 = **(undefined4 **)(param_1 + 0x24);
    uVar2 = **(undefined4 **)(param_1 + 0x28);
  }
  *(undefined1 *)(param_1 + 0xa0) = 0;
  FUN_0092ae43(uVar1,uVar2);
  FUN_00747ee8(uVar1,uVar2);
  return 0;
}


