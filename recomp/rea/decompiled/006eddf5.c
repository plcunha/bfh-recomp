// 006eddf5 FUN_006eddf5 [[006eddf5, 006ede6e]]

void __fastcall FUN_006eddf5(int *param_1)

{
  int *piVar1;
  
  if (param_1[0xd] != 0) {
    (**(code **)(*(int *)param_1[0xd] + 0xac))(0);
  }
  if (param_1[6] != 0) {
    (**(code **)(*(int *)param_1[6] + 0x68))();
  }
  if (param_1[10] != 0) {
    (**(code **)(*(int *)param_1[10] + 0x68))();
    (**(code **)(*(int *)param_1[10] + 0x7c))();
  }
  if (param_1[9] != 0) {
    (**(code **)(*(int *)param_1[9] + 0x68))();
  }
  (**(code **)(*param_1 + 0x2c))();
  piVar1 = (int *)FUN_004f8340();
  (**(code **)(*piVar1 + 0x18))(param_1 + -0x70);
  (**(code **)(param_1[1] + 0x88))(0);
  return;
}


