// 00712e1c FUN_00712e1c [[00712e1c, 00712e3c]]

float10 __fastcall FUN_00712e1c(int param_1)

{
  int iVar1;
  
  iVar1 = *(int *)(param_1 + 0x48);
  return (float10)((*(float *)(iVar1 + 0x14) + *(float *)(iVar1 + 0x10) + *(float *)(iVar1 + 0x30) +
                    *(float *)(iVar1 + 0x40) + *(float *)(iVar1 + 0x4c)) * *(float *)(iVar1 + 0x50))
  ;
}


