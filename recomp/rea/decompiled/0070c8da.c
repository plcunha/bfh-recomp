// 0070c8da FUN_0070c8da [[0070c8da, 0070c8e1]]

int __fastcall FUN_0070c8da(int param_1)

{
  int iVar1;
  
  *(int *)(param_1 + 0x54) = *(int *)(param_1 + 0x54) + -1;
  iVar1 = *(int *)(param_1 + 0x54);
  if (iVar1 == 0) {
    (**(code **)(*(int *)(param_1 + -0x10) + 0x38))(1);
  }
  return iVar1;
}


