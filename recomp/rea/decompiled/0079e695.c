// 0079e695 FUN_0079e695 [[0079e695, 0079e6c5]]

undefined4 __thiscall FUN_0079e695(int param_1,undefined4 param_2,int param_3)

{
  undefined4 uVar1;
  
  FUN_0079ef1e(&param_3,param_3);
  if (param_3 == *(int *)(param_1 + 0x3c)) {
    uVar1 = 0;
  }
  else {
    uVar1 = (**(code **)(**(int **)(param_3 + 0x28) + 0xc))(param_2);
  }
  return uVar1;
}


