// 0079e1b0 FUN_0079e1b0 [[0079e1b0, 0079e1c5]]

undefined4 __fastcall FUN_0079e1b0(int param_1)

{
  char cVar1;
  
  if (*(int **)(param_1 + 0x28) != (int *)0x0) {
    cVar1 = (**(code **)(**(int **)(param_1 + 0x28) + 0x18))();
    if (cVar1 != '\0') {
      return 0;
    }
  }
  return 1;
}


