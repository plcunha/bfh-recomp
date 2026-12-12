// 00929dd0 FUN_00929dd0 [[00929dd0, 00929dfa]]

undefined4 __fastcall FUN_00929dd0(int param_1)

{
  undefined4 uVar1;
  int iStack_8;
  
  iStack_8 = param_1;
  FUN_0092a568(&iStack_8,&stack0x00000004);
  if (iStack_8 == *(int *)(param_1 + 0x50)) {
    uVar1 = 0;
  }
  else {
    uVar1 = *(undefined4 *)(iStack_8 + 0x10);
  }
  return uVar1;
}


