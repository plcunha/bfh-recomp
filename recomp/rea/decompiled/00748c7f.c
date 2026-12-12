// 00748c7f FUN_00748c7f [[00748c7f, 00748d42]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall
FUN_00748c7f(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,undefined4 param_5
            )

{
  char cVar1;
  undefined4 uStack_10;
  undefined4 uStack_c;
  undefined4 uStack_8;
  
  if (*(int *)(param_1 + 0x260) != 6) {
    if ((*(char *)(*(int *)(param_1 + 0x24) + 0x390) == '\0') ||
       (cVar1 = FUN_00501cd9(0xb), cVar1 != '\0')) {
      FUN_0065ab0c(param_2,param_3,param_4,param_5);
    }
    else {
      uStack_10 = 0;
      uStack_c = 0;
      uStack_8 = 0;
      FUN_004128d2(&uStack_10);
      uStack_10 = 0;
      uStack_c = 0;
      uStack_8 = 0;
      FUN_004128d2(&uStack_10);
      FUN_0044e15a(param_1 + 0x198);
      FUN_004975a8(_DAT_00df4ef0);
      cVar1 = FUN_00591e21(&uStack_10);
      if (cVar1 == '\0') {
        FUN_00658f66();
      }
    }
  }
  return;
}


