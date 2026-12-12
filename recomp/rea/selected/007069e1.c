// 007069e1 FUN_007069e1 [[007069e1, 00706a1a]]

undefined4 __fastcall FUN_007069e1(int *param_1)

{
  int iVar1;
  undefined4 uVar2;
  
  iVar1 = (**(code **)(*param_1 + 0xdc))();
  if ((((iVar1 < 4) || (param_1[0x57] == 0)) || (*(char *)(param_1[0x62] + 0xd4) == '\0')) ||
     ((char)param_1[0x5a] != '\0')) {
    uVar2 = 1;
  }
  else {
    uVar2 = 0;
  }
  return uVar2;
}


