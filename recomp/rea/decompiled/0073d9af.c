// 0073d9af FUN_0073d9af [[0073d9af, 0073da08]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

bool __thiscall FUN_0073d9af(int *param_1,int param_2)

{
  int iVar1;
  int extraout_EDX;
  int iVar2;
  
  param_1[0x12] = param_2;
  iVar1 = (**(code **)(*param_1 + 0xc))(_DAT_00e655b4);
  param_1[6] = iVar1;
  iVar1 = FUN_004032af(0x90);
  if (iVar1 == 0) {
    iVar1 = 0;
  }
  else {
    iVar2 = 3;
    do {
      func_0x0073d96d();
      iVar2 = iVar2 + -1;
      iVar1 = extraout_EDX;
    } while (-1 < iVar2);
  }
  param_1[0x16] = iVar1;
  if (iVar1 != 0) {
    param_1[0xf] = 0;
  }
  return iVar1 != 0;
}


