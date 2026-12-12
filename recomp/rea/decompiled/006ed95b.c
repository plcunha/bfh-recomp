// 006ed95b FUN_006ed95b [[006ed95b, 006ed9d3]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __fastcall FUN_006ed95b(int *param_1)

{
  char cVar1;
  int iVar2;
  int *piVar3;
  
  cVar1 = (**(code **)(*param_1 + 0x5c))();
  if ((cVar1 != '\0') && (param_1[-100] != 0)) {
    iVar2 = (**(code **)(**(int **)(param_1[-100] + 0x24) + 0x10))();
    if ((iVar2 == _DAT_00e99668) && (param_1[-100] != 0)) {
      piVar3 = (int *)(**(code **)(*(int *)(param_1[-100] + 0x194) + 0x7c))(0);
      if (((piVar3 != (int *)0x0) && (piVar3 == param_1 + -0x71)) && (param_1[9] != 0)) {
        iVar2 = (**(code **)(*(int *)param_1[9] + 0xf8))();
        if (iVar2 == 0) {
          cVar1 = (**(code **)(*(int *)param_1[9] + 0x11c))();
          if (cVar1 != '\0') {
            return 1;
          }
        }
      }
    }
  }
  return 0;
}


