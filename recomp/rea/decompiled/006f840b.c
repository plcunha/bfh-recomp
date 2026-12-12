// 006f840b FUN_006f840b [[006f840b, 006f842d]]

void __thiscall FUN_006f840b(int param_1,undefined4 param_2)

{
  int *piVar1;
  int iVar2;
  
  piVar1 = (int *)(param_1 + 8);
  iVar2 = 3;
  do {
    if (*piVar1 != 0) {
      (**(code **)(*(int *)*piVar1 + 0x2c))(param_2);
    }
    piVar1 = piVar1 + 1;
    iVar2 = iVar2 + -1;
  } while (iVar2 != 0);
  return;
}


