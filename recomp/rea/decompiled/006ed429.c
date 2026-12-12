// 006ed429 FUN_006ed429 [[006ed429, 006ed49b]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_006ed429(int param_1,int param_2)

{
  int iVar1;
  int *piVar2;
  undefined4 uVar3;
  
  iVar1 = param_2;
  if (param_2 == 1) {
    iVar1 = *(int *)(param_1 + 0x24) + 1;
  }
  *(int *)(param_1 + 0x14) = iVar1;
  if (*(int *)(param_1 + 0x60) != 0) {
    (**(code **)(**(int **)(param_1 + 0x60) + 0x8c))
              (*(undefined4 *)(param_1 + 8 + *(int *)(param_1 + 0x14) * 4));
  }
  if ((*(int *)(param_1 + 0x6c) != 0) && (*(int *)(param_1 + 0x60) != *(int *)(param_1 + 0x74))) {
    piVar2 = (int *)(**(code **)(**(int **)(param_1 + 0x68) + 0xc))(_DAT_00e995bc);
    (**(code **)(*piVar2 + 0x18))(param_2);
    iVar1 = **(int **)(param_1 + 0x60);
    uVar3 = (**(code **)(*piVar2 + 0x1c))();
    (**(code **)(iVar1 + 0x8c))(uVar3);
  }
  return;
}


