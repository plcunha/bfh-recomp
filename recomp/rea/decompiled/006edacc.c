// 006edacc FUN_006edacc [[006edacc, 006edae4]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 __fastcall FUN_006edacc(int *param_1)

{
  float10 fVar1;
  
  fVar1 = (float10)(**(code **)(*param_1 + 0x24))();
  if ((float10)_DAT_00d259c0 <= fVar1) {
    return 1;
  }
  return 0;
}


