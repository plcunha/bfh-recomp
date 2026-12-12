// 00747c7d FUN_00747c7d [[00747c7d, 00747ca9]]

undefined4 __fastcall FUN_00747c7d(int param_1)

{
  int *piVar1;
  undefined4 uVar2;
  
  if (*(int *)(param_1 + 0x68) == -1) {
    piVar1 = (int *)FUN_00465d6f();
    if (piVar1 == (int *)0x0) {
      *(undefined4 *)(param_1 + 0x68) = 0;
    }
    else {
      uVar2 = (**(code **)(*piVar1 + 0x38))();
      *(undefined4 *)(param_1 + 0x68) = uVar2;
    }
  }
  return *(undefined4 *)(param_1 + 0x68);
}


