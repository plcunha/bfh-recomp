// 006f0b43 FUN_006f0b43 [[006f0b43, 006f0ba8]]

void __fastcall FUN_006f0b43(int param_1)

{
  int iVar1;
  undefined4 uVar2;
  
  if (*(int **)(param_1 + 0x2c) != (int *)0x0) {
    iVar1 = **(int **)(param_1 + 0x2c);
    FUN_0044e15a(&stack0x00000010);
    FUN_0044e15a(&stack0x00000004);
    (**(code **)(iVar1 + 0xa8))();
  }
  if (*(int *)(param_1 + 0x14) != 0) {
    iVar1 = (**(code **)(**(int **)(param_1 + 0x2c) + 0xbc))();
    if (iVar1 == 0) {
      uVar2 = (**(code **)(**(int **)(param_1 + 0x14) + 0xdc))(0);
      FUN_006f093c(uVar2,iVar1);
    }
  }
  return;
}


