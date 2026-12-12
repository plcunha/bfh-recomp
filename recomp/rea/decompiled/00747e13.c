// 00747e13 FUN_00747e13 [[00747e13, 00747e27]]

undefined4 __fastcall FUN_00747e13(int param_1)

{
  undefined4 uVar1;
  
  uVar1 = 1;
  if (*(int *)(param_1 + 8) == 1) {
    uVar1 = CONCAT31((int3)((uint)*(int *)(param_1 + -0x234) >> 8),
                     *(undefined1 *)(*(int *)(param_1 + -0x234) + 0x6c8));
  }
  return uVar1;
}


