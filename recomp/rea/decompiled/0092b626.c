// 0092b626 FUN_0092b626 [[0092b626, 0092b68d]]

void __fastcall FUN_0092b626(int *param_1)

{
  int iVar1;
  undefined4 uVar2;
  int *piVar3;
  
  if (((int *)param_1[0x10] != (int *)0x0) && ((param_1[5] & 0x40000000U) != 0)) {
    iVar1 = *(int *)param_1[0x10];
    uVar2 = (**(code **)(*param_1 + 0x88))();
    (**(code **)(iVar1 + 0x54))(uVar2);
    param_1[5] = param_1[5] & 0xbfffffff;
    for (piVar3 = (int *)(**(code **)(*(int *)param_1[0x10] + 0xd0))(); piVar3 != (int *)0x0;
        piVar3 = (int *)(**(code **)(*piVar3 + 0xd0))()) {
      iVar1 = *piVar3;
      uVar2 = (**(code **)(*param_1 + 0x88))();
      (**(code **)(iVar1 + 0x54))(uVar2);
    }
  }
  return;
}


