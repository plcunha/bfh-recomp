// 00711b58 FUN_00711b58 [[00711b58, 00711c2c]]

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void __fastcall FUN_00711b58(int param_1)

{
  int *piVar1;
  char cVar2;
  float10 fVar3;
  float10 fVar4;
  float *pfVar5;
  float fStack_8;
  
  piVar1 = (int *)(param_1 + 0x10);
  cVar2 = (**(code **)(*piVar1 + 0xa8))();
  if (cVar2 != '\0') {
    if ((DAT_0116e390 == (int *)0x0) ||
       (cVar2 = (**(code **)(*DAT_0116e390 + 0xe4))(), cVar2 == '\0')) {
      fStack_8 = (float)(**(code **)(*DAT_0116e390 + 0x68))();
    }
    else {
      fVar3 = (float10)FUN_00465d2c();
      fStack_8 = (float)(fVar3 * (float10)_DAT_00e0d470 + (float10)_DAT_00d2b090);
      fStack_8 = (float)FUN_008ae646();
    }
    fStack_8 = ABS(fStack_8);
    fStack_8 = (float)FUN_00465ca6();
    fStack_8 = ABS(fStack_8);
    pfVar5 = &fStack_8;
    (**(code **)(*piVar1 + 0xa0))(pfVar5);
    fVar3 = (float10)FUN_006e59c4(pfVar5);
    fVar4 = (float10)(**(code **)(*piVar1 + 0x90))();
    pfVar5 = &fStack_8;
    *(float *)(param_1 + 0x90) = (float)(fVar4 * (float10)(double)fVar3);
    (**(code **)(*piVar1 + 0x9c))(pfVar5);
    fVar3 = (float10)FUN_006e59c4(pfVar5);
    fVar4 = (float10)(**(code **)(*piVar1 + 0x90))();
    *(float *)(param_1 + 0x94) = (float)(fVar4 * (float10)(double)fVar3);
  }
  return;
}


