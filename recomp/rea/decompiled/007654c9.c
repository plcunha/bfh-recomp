// 007654c9 FUN_007654c9 [[007654c9, 007654d0]]

int __fastcall FUN_007654c9(int param_1)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 0x300);
  *piVar1 = *piVar1 + -1;
  iVar2 = *piVar1;
  if (iVar2 == 0) {
    (**(code **)(*(int *)(param_1 + -0x74) + 0x14))(1);
  }
  return iVar2;
}


