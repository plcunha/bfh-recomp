// 006adcad FUN_006adcad [[006adcad, 006add4a]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __thiscall FUN_006adcad(int param_1,undefined4 param_2)

{
  int *piVar1;
  undefined4 uVar2;
  int iVar3;
  
  piVar1 = (int *)(**(code **)(*_DAT_011fd0b0 + 0x3c))(param_2);
  if (piVar1 == (int *)0x0) {
    uVar2 = 0xffffffff;
  }
  else {
    piVar1 = (int *)(**(code **)(*piVar1 + 0x50))();
    if (piVar1 == (int *)0x0) {
      uVar2 = 0xffffffff;
    }
    else {
      (**(code **)(*piVar1 + 0x1c))();
      (**(code **)(*piVar1 + 0x54))(0,0x100);
      FUN_0091cae6(0x100);
      iVar3 = (**(code **)(*(int *)piVar1[9] + 0x10))();
      if (iVar3 == _DAT_00e9966c) {
        func_0x006ad4d1(0,piVar1);
        uVar2 = 0;
      }
      else {
        piVar1 = (int *)FUN_004753e9();
        iVar3 = *piVar1;
        uVar2 = (**(code **)(*(int *)(param_1 + -8) + 0x10))(param_1 + -0x19c);
        (**(code **)(iVar3 + 0x10))(uVar2);
        uVar2 = (**(code **)(*piVar1 + 0x30))();
      }
    }
  }
  return uVar2;
}


