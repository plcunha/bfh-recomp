// 006a7b36 FUN_006a7b36 [[006a7b36, 006a7b97]]

void __thiscall FUN_006a7b36(int param_1,char param_2)

{
  int iVar1;
  char cVar2;
  int *piVar3;
  
  if (-1 < param_2) {
    cVar2 = FUN_006a6efd((int)param_2);
    if ((cVar2 != '\0') && (iVar1 = *(int *)(*(int *)(param_1 + 0xd4) + param_2 * 4), iVar1 != 0)) {
      piVar3 = (int *)FUN_004753e9();
      (**(code **)(*piVar3 + 0x2c))();
      if (*(int *)(iVar1 + 0x34) != 0) {
        (**(code **)(*(int *)(param_1 + -0x19c) + 0xf4))(iVar1);
      }
      FUN_0091cd9b(0x3f800000);
    }
  }
  return;
}


