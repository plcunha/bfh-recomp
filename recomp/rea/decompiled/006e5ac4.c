// 006e5ac4 FUN_006e5ac4 [[006e5ac4, 006e5b63]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_006e5ac4(int *param_1)

{
  int iVar1;
  int *piVar2;
  
  iVar1 = (**(code **)(*param_1 + 0x50))(_DAT_00d3a9c4,_DAT_00d3a9c4);
  param_1[0x6a] = iVar1;
  iVar1 = (**(code **)(*param_1 + 0x50))(_DAT_00d3a9d4,_DAT_00d3a9d4);
  param_1[0x6b] = iVar1;
  iVar1 = (**(code **)(*param_1 + 0x50))(_DAT_00d3a9f4,_DAT_00d3a9f4);
  param_1[0x6c] = iVar1;
  iVar1 = (**(code **)(*param_1 + 0x50))(_DAT_00d3aa04,_DAT_00d3aa04);
  param_1[0x6d] = iVar1;
  iVar1 = (**(code **)(*param_1 + 0x50))(_DAT_00d3aa14,_DAT_00d3aa14);
  param_1[0x6e] = iVar1;
  iVar1 = (**(code **)(*param_1 + 0x50))(_DAT_00d3aa24,_DAT_00d3aa24);
  param_1[0x6f] = iVar1;
  piVar2 = (int *)(**(code **)(*param_1 + 0x50))(_DAT_00d3a9e4,_DAT_00d3a9e4);
  param_1[0x70] = (int)piVar2;
  if (piVar2 != (int *)0x0) {
    (**(code **)(*piVar2 + 0x20))(param_1[0x69]);
  }
  return;
}


