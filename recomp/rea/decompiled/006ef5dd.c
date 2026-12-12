// 006ef5dd FUN_006ef5dd [[006ef5dd, 006ef634]]

void __thiscall FUN_006ef5dd(int param_1,uint param_2,undefined4 param_3)

{
  int iVar1;
  
  if ((int)param_2 < 0) {
    param_2 = 0;
  }
  if (*(int *)(param_1 + 0x24) != 0) {
    iVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0xfc))();
    if (param_2 < (uint)(*(int *)(iVar1 + 8) - *(int *)(iVar1 + 4) >> 2)) {
      iVar1 = (**(code **)(**(int **)(param_1 + 0x24) + 0xfc))();
      *(undefined4 *)(*(int *)(iVar1 + 4) + param_2 * 4) = param_3;
      if (*(int *)(param_1 + 0x34) != 0) {
        (**(code **)(**(int **)(param_1 + 0x34) + 0x98))(param_3);
      }
    }
  }
  return;
}


