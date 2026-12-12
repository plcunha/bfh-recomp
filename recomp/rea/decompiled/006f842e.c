// 006f842e FUN_006f842e [[006f842e, 006f8450]]

void __thiscall FUN_006f842e(int param_1,undefined4 param_2)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 8);
  iVar2 = 3;
  do {
    if (*piVar1 != 0) {
      (**(code **)(*(int *)*piVar1 + 0x34))(param_2);
    }
    piVar1 = piVar1 + 1;
    iVar2 = iVar2 + -1;
  } while (iVar2 != 0);
  return;
}


