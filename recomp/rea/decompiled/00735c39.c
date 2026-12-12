// 00735c39 FUN_00735c39 [[00735c39, 00735c7e]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

float10 __fastcall FUN_00735c39(int param_1)

{
  int iVar1;
  float fVar2;
  
  iVar1 = *(int *)(param_1 + 0x28);
  if (iVar1 != 0) {
    fVar2 = (float)iVar1;
    if (iVar1 < 0) {
      fVar2 = fVar2 + _DAT_00d26090;
    }
    return (float10)((*(float *)(*(int *)(param_1 + 0x2c) * 0xc0 + *(int *)(param_1 + 0x58)) -
                     *(float *)(*(int *)(param_1 + 0x30) * 0xc0 + *(int *)(param_1 + 0x58))) / fVar2
                    );
  }
  return (float10)0;
}


