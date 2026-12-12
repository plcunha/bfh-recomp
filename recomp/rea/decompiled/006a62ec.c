// 006a62ec thunk_FUN_0092b7cf [[006a62ec, 006a62f0]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall thunk_FUN_0092b7cf(int param_1,int *param_2)

{
  int *piVar1;
  
  if ((param_2 != (int *)0x0) && (param_2[0xd] != 0)) {
    FUN_0092b39a();
    piVar1 = *(int **)(param_1 + 0x3c);
    if (piVar1 == param_2) {
      *(int *)(param_1 + 0x3c) = param_2[0xe];
      (**(code **)(*param_2 + 0x168))(0);
      if (*(int *)(param_1 + 0x3c) == 0) {
        *(uint *)(param_1 + 0x14) = *(uint *)(param_1 + 0x14) & 0xff7fffff;
      }
    }
    else if (piVar1 != (int *)0x0) {
      (**(code **)(*piVar1 + 0x164))(param_2);
    }
    (**(code **)(*_DAT_011d6a30 + 0x14))(param_2);
    if ((int *)param_2[0x13] != (int *)0x0) {
      (**(code **)(*(int *)param_2[0x13] + 0x148))(1);
    }
    if ((int *)param_2[0x14] != (int *)0x0) {
      (**(code **)(*(int *)param_2[0x14] + 0x1c))();
    }
  }
  return;
}


