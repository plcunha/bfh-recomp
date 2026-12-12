// 0074d12a FUN_0074d12a [[0074d12a, 0074d1b1]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __thiscall FUN_0074d12a(int param_1,int param_2,int *param_3,undefined4 param_4)

{
  char cVar1;
  int *piVar2;
  undefined4 uVar3;
  
  if (param_2 == 2) {
    *(undefined4 *)(param_1 + 0x32c) = 9;
    if (param_3 == (int *)0x0) goto LAB_0074d19d;
    cVar1 = (**(code **)(*param_3 + 0x70))();
    if (cVar1 == '\0') {
      func_0x0074c728(1);
      FUN_00747f84();
    }
    piVar2 = (int *)(**(code **)(*_DAT_011fd0b4 + 0x30))();
    if (param_3 != piVar2) goto LAB_0074d19d;
    uVar3 = 2;
  }
  else {
    if ((param_2 != 3) || (*(undefined1 *)(param_1 + 0x2ac) = 0, param_3 == (int *)0x0))
    goto LAB_0074d19d;
    piVar2 = (int *)(**(code **)(*_DAT_011fd0b4 + 0x30))();
    if (param_3 != piVar2) goto LAB_0074d19d;
    uVar3 = 3;
  }
  FUN_0074cf5a(0,uVar3);
LAB_0074d19d:
  FUN_0065a6b9(param_2,param_3,param_4);
  return;
}


