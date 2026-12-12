// 007a8978 FUN_007a8978 [[007a8978, 007a89b0]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

float10 __fastcall FUN_007a8978(int param_1)

{
  float fVar1;
  float fVar2;
  float10 fVar3;
  
  fVar1 = *(float *)(*(int *)(param_1 + 600) + 0x528);
  fVar2 = (float)_DAT_00e27a90;
  fVar3 = (float10)FUN_007640ff(*(undefined4 *)(param_1 + 0x290));
  return (float10)(float)((float10)(fVar1 * fVar2) / fVar3);
}


