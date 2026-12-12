// 0082af45 FUN_0082af45 [[0082af45, 0082af90]]

undefined4 __thiscall FUN_0082af45(int param_1,undefined4 param_2,undefined4 param_3)

{
  undefined4 uVar1;
  
  if (*(char *)(param_1 + 0x105) != '\0') {
    WaitForSingleObject(*(undefined4 *)(param_1 + 0x108),0xffffffff);
  }
  uVar1 = FUN_008488eb(param_2,param_3);
  if (*(char *)(param_1 + 0x105) != '\0') {
    ReleaseMutex(*(undefined4 *)(param_1 + 0x108));
  }
  return uVar1;
}


