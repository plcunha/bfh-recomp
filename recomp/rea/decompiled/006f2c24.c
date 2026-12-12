// 006f2c24 FUN_006f2c24 [[006f2c24, 006f2c97]]

undefined4 __fastcall FUN_006f2c24(int *param_1)

{
  uint uVar1;
  undefined3 uVar3;
  undefined4 uVar2;
  bool bVar4;
  
  uVar1 = FUN_008649c7();
  if (uVar1 < (uint)param_1[0x1a]) {
LAB_006f2c34:
    uVar3 = (undefined3)(uVar1 >> 8);
    bVar4 = true;
  }
  else {
    if (param_1[9] != 0) {
      uVar1 = (**(code **)(*(int *)param_1[9] + 0x6c))(0);
      if ((char)uVar1 != '\0') goto LAB_006f2c34;
    }
    if (param_1[5] != 0) {
      uVar1 = (**(code **)(*(int *)param_1[5] + 0x6c))(0);
      if ((char)uVar1 != '\0') goto LAB_006f2c34;
    }
    if (param_1[7] != 0) {
      uVar1 = (**(code **)(*(int *)param_1[7] + 0x6c))(0);
      if ((char)uVar1 != '\0') goto LAB_006f2c34;
    }
    if (param_1[0xd] != 0) {
      uVar1 = (**(code **)(*(int *)param_1[0xd] + 0x6c))(0);
      if ((char)uVar1 != '\0') goto LAB_006f2c34;
    }
    uVar2 = (**(code **)(*param_1 + 0x2c))();
    bVar4 = (char)uVar2 != '\0';
    uVar3 = (undefined3)((uint)uVar2 >> 8);
  }
  return CONCAT31(uVar3,!bVar4);
}


