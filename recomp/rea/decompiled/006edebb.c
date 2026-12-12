// 006edebb FUN_006edebb [[006edebb, 006edefc]]

void __fastcall FUN_006edebb(int param_1)

{
  int iVar1;
  undefined4 uVar2;
  
  if ((*(int *)(param_1 + 0x40) != 0) && (*(int *)(param_1 + 0x204) != 0)) {
    iVar1 = **(int **)(param_1 + 0x40);
    uVar2 = FUN_0085129e();
    (**(code **)(iVar1 + 0x54))(uVar2);
    iVar1 = **(int **)(param_1 + 0x40);
    uVar2 = (**(code **)(**(int **)(param_1 + 0x40) + 0x60))();
    (**(code **)(iVar1 + 0x58))(0,uVar2);
    return;
  }
  FUN_0092b626();
  return;
}


