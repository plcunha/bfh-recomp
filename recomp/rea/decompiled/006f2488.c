// 006f2488 FUN_006f2488 [[006f2488, 006f25a4]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_006f2488(int *param_1)

{
  int iVar1;
  undefined4 uVar2;
  
  iVar1 = (**(code **)(*param_1 + 0x50))(_DAT_00d3a924,_DAT_00d3a924);
  param_1[0x76] = iVar1;
  iVar1 = (**(code **)(*param_1 + 0x50))(_DAT_00d3a934,_DAT_00d3a934);
  param_1[0x7a] = iVar1;
  iVar1 = (**(code **)(*param_1 + 0x50))(_DAT_00d3a954,_DAT_00d3a954);
  param_1[0x7d] = iVar1;
  iVar1 = (**(code **)(*param_1 + 0x50))(_DAT_00d3a944,_DAT_00d3a944);
  param_1[0x7b] = iVar1;
  iVar1 = (**(code **)(*param_1 + 0x50))(_DAT_00d3a964,_DAT_00d3a964);
  param_1[0x79] = iVar1;
  iVar1 = (**(code **)(*param_1 + 0x50))(_DAT_00d3a984,_DAT_00d3a984);
  param_1[0x78] = iVar1;
  iVar1 = (**(code **)(*param_1 + 0x50))(_DAT_00d3a994,_DAT_00d3a994);
  param_1[0x7c] = iVar1;
  iVar1 = (**(code **)(*param_1 + 0x50))(_DAT_00d3a974,_DAT_00d3a974);
  param_1[0x7e] = iVar1;
  iVar1 = (**(code **)(*param_1 + 0x50))(_DAT_00d3aa34,_DAT_00d3aa34);
  param_1[0x7f] = iVar1;
  param_1[0x82] = param_1[0x79];
  param_1[0x83] = param_1[0x7e];
  FUN_00781108();
  FUN_006eed44();
  if (*(char *)(param_1[0x91] + 0x32d) != '\0') {
    FUN_006f129a(8,0);
  }
  iVar1 = param_1[0x71];
  uVar2 = (**(code **)(*(int *)(param_1[0x91] + 0x2c0) + 0x14))();
  (**(code **)(iVar1 + 0x1e8))(uVar2);
  return;
}


