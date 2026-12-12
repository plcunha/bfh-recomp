// 006a600d FUN_006a600d [[006a600d, 006a603b]]

void __thiscall FUN_006a600d(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 *puVar1;
  undefined4 uVar2;
  
  puVar1 = (undefined4 *)(param_1 + 0x10c);
  uVar2 = *puVar1;
  *puVar1 = param_2;
  (**(code **)(**(int **)(param_1 + -0x14c) + 0x98))(param_3,param_4);
  *puVar1 = uVar2;
  return;
}


