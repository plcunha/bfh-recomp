// 0072ba56 FUN_0072ba56 [[0072ba56, 0072bacc]]

void __fastcall FUN_0072ba56(int param_1)

{
  int *piVar1;
  int iVar2;
  uint uVar3;
  
  iVar2 = *(int *)(*(int *)(param_1 + 0x50) + 0x34);
  if (((iVar2 != -1) && (iVar2 < *(int *)(param_1 + 0xc) - *(int *)(param_1 + 8) >> 2)) &&
     (iVar2 = (*(int *)(param_1 + 0xc) - *(int *)(param_1 + 8) >> 2) - iVar2, 0 < iVar2)) {
    do {
      FUN_0072c5f0();
      iVar2 = iVar2 + -1;
    } while (iVar2 != 0);
  }
  if ((*(int *)(*(int *)(param_1 + 0x50) + 0x38) != -1) &&
     (uVar3 = 0, *(int *)(param_1 + 0xc) - *(int *)(param_1 + 8) >> 2 != 0)) {
    do {
      iVar2 = *(int *)(*(int *)(param_1 + 0x50) + 0x38);
      piVar1 = (int *)(*(int *)(param_1 + 8) + uVar3 * 4);
      if (iVar2 < *piVar1) {
        *piVar1 = iVar2;
      }
      uVar3 = uVar3 + 1;
    } while (uVar3 < (uint)(*(int *)(param_1 + 0xc) - *(int *)(param_1 + 8) >> 2));
  }
  return;
}


