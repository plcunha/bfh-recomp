// 00727dc5 FUN_00727dc5 [[00727dc5, 00727e05]]

undefined4 __thiscall FUN_00727dc5(int param_1,int param_2)

{
  int iVar1;
  undefined4 uVar2;
  int *piVar3;
  uint uVar4;
  
  if (param_2 == *(int *)(param_1 + 0x1c)) {
LAB_00727dcf:
    uVar2 = 1;
  }
  else {
    iVar1 = *(int *)(param_1 + 0x8c);
    uVar4 = 0;
    if (*(int *)(iVar1 + 0x3c) - *(int *)(iVar1 + 0x38) >> 2 != 0) {
      piVar3 = *(int **)(iVar1 + 0x38);
      do {
        if (*piVar3 == param_2) goto LAB_00727dcf;
        uVar4 = uVar4 + 1;
        piVar3 = piVar3 + 1;
      } while (uVar4 < (uint)(*(int *)(iVar1 + 0x3c) - *(int *)(iVar1 + 0x38) >> 2));
    }
    uVar2 = 0;
  }
  return uVar2;
}


