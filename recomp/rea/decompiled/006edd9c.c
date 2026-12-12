// 006edd9c FUN_006edd9c [[006edd9c, 006eddf4]]

void __thiscall FUN_006edd9c(int *param_1,undefined4 param_2)

{
  int iVar1;
  int *piVar2;
  undefined4 uVar3;
  
  (**(code **)(param_1[1] + 0x88))(param_2);
  piVar2 = (int *)FUN_004f8340();
  iVar1 = *piVar2;
  uVar3 = (**(code **)(*param_1 + 0x30))();
  (**(code **)(iVar1 + 0x10))(param_1 + -0x70,uVar3);
  if (param_1[6] != 0) {
    (**(code **)(*(int *)param_1[6] + 0x78))();
  }
  if (param_1[10] != 0) {
    (**(code **)(*(int *)param_1[10] + 0x78))();
  }
  return;
}


