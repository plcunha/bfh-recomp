// 007d1e00 FUN_007d1e00 [[007d1e00, 007d1e74]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int * __thiscall FUN_007d1e00(int *param_1,undefined4 param_2)

{
  int *piVar1;
  undefined4 uVar2;
  undefined1 *puVar3;
  undefined1 auStack_10 [12];
  
  piVar1 = (int *)(**(code **)(*param_1 + 0x17c))();
  if (piVar1 == (int *)0x0) {
    param_1 = (int *)FUN_0084f4ff();
  }
  else {
    puVar3 = auStack_10;
    (**(code **)(*piVar1 + 0x40))(puVar3,param_2);
    FUN_00492e69(puVar3,param_2);
    puVar3 = auStack_10;
    param_1 = param_1 + 0x53;
    uVar2 = (**(code **)(*piVar1 + 0x68))(puVar3);
    FUN_006cbcd1(uVar2,puVar3);
    FUN_006d1dd6(_DAT_00e537d8);
    uVar2 = (**(code **)(*piVar1 + 0x58))();
    FUN_00487dee(uVar2);
  }
  return param_1;
}


