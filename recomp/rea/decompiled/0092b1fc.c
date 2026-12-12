// 0092b1fc FUN_0092b1fc [[0092b1fc, 0092b21b]]

undefined4 __thiscall FUN_0092b1fc(int param_1,undefined4 param_2)

{
  char cVar1;
  
  if ((*(int *)(param_1 + 0x48) != 0) &&
     (cVar1 = (**(code **)(**(int **)(param_1 + 0x48) + 0x28))(param_2), cVar1 != '\0')) {
    return 1;
  }
  return 0;
}


