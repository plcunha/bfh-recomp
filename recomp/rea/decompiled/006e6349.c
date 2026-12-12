// 006e6349 FUN_006e6349 [[006e6349, 006e63ff]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_006e6349(int *param_1)

{
  int iVar1;
  int *piVar2;
  
  FUN_00781108();
  iVar1 = (**(code **)(*param_1 + 0x180))();
  if (iVar1 == 0) {
    (**(code **)(*param_1 + 0x54))(0,0xc00);
    (**(code **)(*param_1 + 0x174))(0,0xc00);
  }
  iVar1 = (**(code **)(*param_1 + 0xd0))();
  if (iVar1 != 0) {
    *(undefined1 *)((int)param_1 + 0x1e1) = 1;
  }
  (**(code **)(*param_1 + 0xb0))();
  (**(code **)(*(int *)(param_1[0x69] + 0x2a4) + 0x24))();
  (**(code **)(*param_1 + 0x184))();
  if (*(char *)(param_1[0x69] + 0x327) != '\0') {
    for (piVar2 = (int *)(**(code **)(*param_1 + 0xec))(); piVar2 != (int *)0x0;
        piVar2 = (int *)piVar2[0xe]) {
      iVar1 = (**(code **)(*(int *)piVar2[9] + 0x10))();
      if (iVar1 == _DAT_00e995fc) {
        iVar1 = (**(code **)(*piVar2 + 0xc))(_DAT_00e99570);
        param_1[0x93] = iVar1;
        return;
      }
    }
  }
  return;
}


