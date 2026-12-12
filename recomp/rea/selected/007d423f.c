// 007d423f FUN_007d423f [[007d423f, 007d432e]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __thiscall FUN_007d423f(int param_1,float param_2)

{
  int iVar1;
  int iVar2;
  uint *in_stack_00000018;
  
  if (((*(char *)(param_1 + 0xc) != '\0') && (*(int *)(param_1 + 0x118) != 0)) &&
     (_DAT_00d2b174 < param_2)) {
    iVar2 = *(int *)(param_1 + 0x11c);
    FUN_007d1a33(param_2 / (float)_DAT_00d784c8);
    iVar1 = FUN_008ae610();
    if (0xe < iVar1) {
      iVar1 = 0xe;
    }
    iVar2 = iVar2 - iVar1;
    if (((iVar2 < 0) && (iVar2 = iVar2 + 0x10, iVar2 < 0)) || (0xf < iVar2)) {
      iVar2 = 0xf;
    }
    iVar1 = iVar2 + -1;
    if (iVar1 < 0) {
      iVar1 = 0xf;
    }
    iVar1 = iVar1 * 0x28;
    FUN_004128d2(*(int *)(param_1 + 0x118) + iVar1);
    FUN_004128d2(*(int *)(param_1 + 0x118) + iVar2 * 0x28);
    FUN_007313b5(iVar1 + 0xc + *(int *)(param_1 + 0x118));
    FUN_007313b5(iVar2 * 0x28 + 0xc + *(int *)(param_1 + 0x118));
    if (in_stack_00000018 != (uint *)0x0) {
      *in_stack_00000018 = (uint)*(byte *)(iVar1 + 0x1c + *(int *)(param_1 + 0x118));
    }
    return 1;
  }
  return 0;
}


