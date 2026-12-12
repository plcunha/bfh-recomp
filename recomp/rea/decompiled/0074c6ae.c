// 0074c6ae FUN_0074c6ae [[0074c6ae, 0074c727]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_0074c6ae(int *param_1,undefined4 param_2)

{
  char cVar1;
  undefined4 uVar2;
  undefined4 uStack_10;
  undefined4 uStack_c;
  undefined4 uStack_8;
  
  FUN_0074dd92();
  cVar1 = (**(code **)(*param_1 + 0x18))(param_1[2],0,param_2,1);
  if (cVar1 == '\0') {
    FUN_004f8353();
  }
  uStack_10 = 0;
  uStack_c = 0;
  uStack_8 = _DAT_00d2b170;
  FUN_004128d2(&uStack_10);
  uVar2 = FUN_00851232();
  FUN_00478dfc(uVar2);
  FUN_00747f84();
  return;
}


