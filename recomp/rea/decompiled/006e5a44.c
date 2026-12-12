// 006e5a44 FUN_006e5a44 [[006e5a44, 006e5aa9]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_006e5a44(int *param_1)

{
  char cVar1;
  
  (**(code **)(param_1[0x65] + 0x18))(0);
  FUN_00781332();
  cVar1 = (**(code **)(param_1[0x65] + 0xbc))();
  if (cVar1 != '\0') {
    (**(code **)(*param_1 + 0x4c))(_DAT_00ea1ee4,0);
  }
  param_1[0x6a] = 0;
  param_1[0x6b] = 0;
  param_1[0x6c] = 0;
  param_1[0x6d] = 0;
  param_1[0x6e] = 0;
  param_1[0x6f] = 0;
  param_1[0x70] = 0;
  return;
}


