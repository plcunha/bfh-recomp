// 00727e06 FUN_00727e06 [[00727e06, 00727e65]]

longlong __fastcall FUN_00727e06(int param_1)

{
  int iVar1;
  undefined3 uVar2;
  uint uVar3;
  int iVar4;
  
  iVar1 = *(int *)(param_1 + 0x8c);
  uVar3 = *(int *)(iVar1 + 0x3c) - *(int *)(iVar1 + 0x38) >> 2;
  uVar2 = (undefined3)((uint)iVar1 >> 8);
  if (1 < uVar3) {
    uVar3 = 0;
    iVar4 = 0;
    if (*(int *)(iVar1 + 0x3c) - *(int *)(iVar1 + 0x38) >> 2 != 0) {
      do {
        iVar4 = *(int *)(iVar1 + 0x38);
        if (*(int *)(iVar4 + uVar3 * 4) == *(int *)(param_1 + 0x1c)) {
          uVar3 = uVar3 + 1;
          if ((uint)(*(int *)(iVar1 + 0x3c) - iVar4 >> 2) <= uVar3) {
            uVar3 = 0;
          }
          *(undefined4 *)(param_1 + 0x1c) = *(undefined4 *)(iVar4 + uVar3 * 4);
        }
        iVar4 = iVar1 + 0x34;
        uVar3 = uVar3 + 1;
      } while (uVar3 < (uint)(*(int *)(iVar1 + 0x3c) - *(int *)(iVar1 + 0x38) >> 2));
    }
    return CONCAT44(iVar4,CONCAT31(uVar2,1));
  }
  return (ulonglong)CONCAT43(uVar3,uVar2) << 8;
}


