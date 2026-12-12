// 00829860 FUN_00829860 [[00829860, 00829889]]

undefined4 __fastcall FUN_00829860(int param_1)

{
  int *piVar1;
  undefined4 uVar2;
  int iStack_8;
  
  iStack_8 = param_1;
  piVar1 = (int *)FUN_0082960b(&iStack_8,&stack0x00000004);
  if (*piVar1 == *(int *)(param_1 + 0xc)) {
    uVar2 = 0;
  }
  else {
    uVar2 = *(undefined4 *)(*piVar1 + 0x10);
  }
  return uVar2;
}


