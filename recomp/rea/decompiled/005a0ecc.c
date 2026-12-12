// 005a0ecc FUN_005a0ecc [[005a0ecc, 005a0ed3]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __thiscall FUN_005a0ecc(int param_1,int param_2)

{
  int iVar1;
  int iVar2;
  
  iVar2 = param_1 + -0x40;
  iVar1 = iVar2;
  if (((param_2 != _DAT_00e78f80) && (param_2 != _DAT_00e655b0)) &&
     ((param_2 != _DAT_00e655b4 || (iVar1 = param_1, iVar2 == 0)))) {
    iVar1 = 0;
  }
  return iVar1;
}


