// 0074c613 FUN_0074c613 [[0074c613, 0074c6ad]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_0074c613(int *param_1,undefined4 param_2)

{
  char cVar1;
  int *piVar2;
  int iVar3;
  undefined4 uVar4;
  undefined4 uStack_10;
  undefined4 uStack_c;
  undefined4 uStack_8;
  
  FUN_0074dd92();
  piVar2 = (int *)FUN_00465d6f();
  if (piVar2 != (int *)0x0) {
    iVar3 = (**(code **)(*piVar2 + 0x1b8))();
    cVar1 = (**(code **)(*param_1 + 0x18))(iVar3,0,param_2,1);
    if (cVar1 == '\0') {
      FUN_004f8353();
    }
    uStack_8 = _DAT_00d2b170;
    uStack_10 = 0;
    uStack_c = 0;
    param_1[0x34] = iVar3;
    FUN_004128d2(&uStack_10);
    uVar4 = FUN_00851232();
    FUN_00478dfc(uVar4);
    FUN_00747f84();
  }
  return;
}


