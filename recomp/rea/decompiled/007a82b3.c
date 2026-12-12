// 007a82b3 FUN_007a82b3 [[007a82b3, 007a82f9]]

void __fastcall FUN_007a82b3(int param_1)

{
  int iVar1;
  
  FUN_0065a12a();
  FUN_007a8140();
  iVar1 = FUN_0091cbd0();
  if (iVar1 != 0) {
    *(int *)(param_1 + 0x2a4) = iVar1;
  }
  if (*(int **)(param_1 + 0x88) != (int *)0x0) {
    (**(code **)(**(int **)(param_1 + 0x88) + 0x40))(0);
  }
  FUN_007cad1f(param_1);
  return;
}


