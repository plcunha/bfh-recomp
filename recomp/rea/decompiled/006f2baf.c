// 006f2baf FUN_006f2baf [[006f2baf, 006f2c23]]

undefined4 __fastcall FUN_006f2baf(int param_1)

{
  uint uVar1;
  undefined3 uVar3;
  undefined4 uVar2;
  bool bVar4;
  
  uVar1 = FUN_008649c7();
  if (uVar1 < *(uint *)(param_1 + 0x6c)) {
LAB_006f2bbf:
    uVar3 = (undefined3)(uVar1 >> 8);
    bVar4 = true;
  }
  else {
    if (*(int *)(param_1 + 0x28) != 0) {
      uVar1 = (**(code **)(**(int **)(param_1 + 0x28) + 0x6c))(0);
      if ((char)uVar1 != '\0') goto LAB_006f2bbf;
    }
    if (*(int *)(param_1 + 0x18) != 0) {
      uVar1 = (**(code **)(**(int **)(param_1 + 0x18) + 0x6c))(0);
      if ((char)uVar1 != '\0') goto LAB_006f2bbf;
    }
    if (*(int *)(param_1 + 0x20) != 0) {
      uVar1 = (**(code **)(**(int **)(param_1 + 0x20) + 0x6c))(0);
      if ((char)uVar1 != '\0') goto LAB_006f2bbf;
    }
    if (*(int *)(param_1 + 0x38) != 0) {
      uVar1 = (**(code **)(**(int **)(param_1 + 0x38) + 0x6c))(0);
      if ((char)uVar1 != '\0') goto LAB_006f2bbf;
    }
    uVar2 = (**(code **)(*(int *)(param_1 + 4) + 0x2c))();
    bVar4 = (char)uVar2 != '\0';
    uVar3 = (undefined3)((uint)uVar2 >> 8);
  }
  return CONCAT31(uVar3,!bVar4);
}


