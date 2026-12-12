// 00747e35 FUN_00747e35 [[00747e35, 00747e50]]

undefined4 __fastcall FUN_00747e35(int param_1)

{
  undefined4 uVar1;
  
  uVar1 = 1;
  if (*(int *)(param_1 + 8) == 1) {
    uVar1 = CONCAT31((int3)((uint)*(int *)(param_1 + -0x234) >> 8),
                     *(char *)(*(int *)(param_1 + -0x234) + 0x6c9) == '\0');
  }
  return uVar1;
}


