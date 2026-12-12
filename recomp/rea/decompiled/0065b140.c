// 0065b140 FUN_0065b140 [[0065b140, 0065b178]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __fastcall FUN_0065b140(int *param_1)

{
  char cVar1;
  int iVar2;
  undefined4 uVar3;
  
  (**(code **)(*param_1 + 0xc))(_DAT_00e9958c);
  iVar2 = FUN_00465d6f();
  if (iVar2 != 0) {
    uVar3 = FUN_0084f4ff();
    cVar1 = FUN_00591e21(uVar3);
    if (cVar1 == '\0') {
      return 1;
    }
  }
  return 0;
}


